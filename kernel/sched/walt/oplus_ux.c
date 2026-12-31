// SPDX-License-Identifier: GPL-2.0-only
/*
 * The thread hints of ColorOS ("UX tasks"): main and render threads of the app
 * in front, SurfaceFlinger, animations. The interface is the one of the OnePlus
 * 5.4 kernels (sched_assist_common.c, Copyright (C) 2020-2022 Oplus). Instead of
 * a scheduler of its own it uses what WALT has: a marked thread gets a bonus
 * when it wakes up and prefers an idle CPU.
 *
 * /sys/module/oplus_ux/parameters/enabled turns the effect off and on.
 */
#include <linux/compat.h>
#include <linux/cred.h>
#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/sched.h>
#include <linux/sched/task.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/uidgid.h>

#include "../sched.h"

#define CMD_UX_READ	_IOR(0x27, 0, int[2])
#define CMD_UX_WRITE	_IOW(0x27, 1, int[3])

#define UX_ANIMATOR	BIT(2)
#define UX_TYPES	(BIT(0) | BIT(1) | BIT(2) | BIT(3))
#define UX_SET		BIT(7)
#define UX_RESET	BIT(8)
#define UX_SET_PRIO	BIT(9)

#define IM_LAUNCHER_NON_UX_RENDER	9

bool oplus_ux_enabled __read_mostly = true;
module_param_named(enabled, oplus_ux_enabled, bool, 0644);

static DEFINE_SPINLOCK(ux_lock);

/* what the bits mean when written, without the priority inside UX */
static u8 ux_next(u8 old, u32 val)
{
	u8 type = val & UX_TYPES;

	if (val & UX_RESET)
		return type;
	if (val & UX_SET)
		return type ? old | type : old & UX_ANIMATOR;
	if (val & UX_SET_PRIO)
		return old;
	return type ? old & ~type : old & UX_ANIMATOR;
}

static int ux_write(struct task_struct *p, u32 val)
{
	unsigned long flags;
	int ret;

	spin_lock_irqsave(&ux_lock, flags);
	ret = ux_next(p->wts.oplus_ux, val);
	WRITE_ONCE(p->wts.oplus_ux, ret);
	spin_unlock_irqrestore(&ux_lock, flags);
	return ret;
}

static bool from_system(void)
{
	uid_t uid = from_kuid(&init_user_ns, current_uid());

	return uid == 0 || uid == 1000 || capable(CAP_SYS_NICE);
}

static struct task_struct *ux_find(pid_t tid)
{
	struct task_struct *p;

	rcu_read_lock();
	p = tid > 0 ? find_task_by_vpid(tid) : NULL;
	if (p)
		get_task_struct(p);
	rcu_read_unlock();
	return p;
}

static long ux_ioctl(unsigned int cmd, int __user *arg, bool app)
{
	struct task_struct *p;
	int v[3] = { 0, };
	long ret;

	if (cmd != CMD_UX_READ && cmd != CMD_UX_WRITE)
		return -ENOTTY;
	if (copy_from_user(v, arg, _IOC_SIZE(cmd)))
		return -EFAULT;
	p = ux_find(v[1]);
	if (!p)
		return -ESRCH;
	/* an app may only mark its own threads */
	if (app ? p->tgid != current->tgid : !from_system())
		ret = -EPERM;
	else if (task_tgid_vnr(p) != v[0])
		ret = -EINVAL;
	else if (cmd == CMD_UX_READ)
		ret = READ_ONCE(p->wts.oplus_ux);
	else
		ret = ux_write(p, v[2]);
	put_task_struct(p);
	return ret;
}

static long ux_task_ioctl(struct file *f, unsigned int cmd, unsigned long arg)
{
	return ux_ioctl(cmd, (int __user *)arg, false);
}

static long ux_task_app_ioctl(struct file *f, unsigned int cmd, unsigned long arg)
{
	return ux_ioctl(cmd, (int __user *)arg, true);
}

#ifdef CONFIG_COMPAT
static long ux_task_compat(struct file *f, unsigned int cmd, unsigned long arg)
{
	return ux_ioctl(cmd, compat_ptr(arg), false);
}

static long ux_task_app_compat(struct file *f, unsigned int cmd, unsigned long arg)
{
	return ux_ioctl(cmd, compat_ptr(arg), true);
}
#endif

/* "p <tid> <value>" */
static int parse(const char __user *ubuf, size_t count, int *tid, int *val)
{
	char buf[48], c;

	if (!count || count >= sizeof(buf))
		return -EINVAL;
	if (copy_from_user(buf, ubuf, count))
		return -EFAULT;
	buf[count] = '\0';
	if (sscanf(buf, "%c %d %d", &c, tid, val) != 3 || c != 'p')
		return -EINVAL;
	return 0;
}

static ssize_t ux_task_write(struct file *f, const char __user *ubuf,
			     size_t count, loff_t *pos)
{
	struct task_struct *p;
	int tid, val, rc;

	if (!from_system())
		return -EPERM;
	rc = parse(ubuf, count, &tid, &val);
	if (rc)
		return rc;
	p = ux_find(tid);
	if (!p)
		return -ESRCH;
	ux_write(p, val);
	put_task_struct(p);
	return count;
}

/* Names of threads for other parts of the OPLUS scheduler. One of them is a UX hint. */
static ssize_t im_write(const char __user *ubuf, size_t count, bool app)
{
	struct task_struct *p;
	int tid, val, rc;

	if (!app && !from_system())
		return -EPERM;
	rc = parse(ubuf, count, &tid, &val);
	if (rc)
		return rc;
	if (val != IM_LAUNCHER_NON_UX_RENDER)
		return count;
	p = ux_find(tid);
	if (!p)
		return count;
	if (!app || p->tgid == current->tgid)
		ux_write(p, UX_SET | BIT(1));
	put_task_struct(p);
	return count;
}

static ssize_t im_flag_write(struct file *f, const char __user *ubuf,
			     size_t count, loff_t *pos)
{
	return im_write(ubuf, count, false);
}

static ssize_t im_flag_app_write(struct file *f, const char __user *ubuf,
				 size_t count, loff_t *pos)
{
	return im_write(ubuf, count, true);
}

/* reading ux_task lists the marked threads */
static int ux_task_show(struct seq_file *m, void *v)
{
	struct task_struct *g, *p;

	if (!from_system())
		return -EPERM;
	rcu_read_lock();
	for_each_process_thread(g, p) {
		u8 ux = READ_ONCE(p->wts.oplus_ux);

		if (ux)
			seq_printf(m, "%d %d %d %s\n", task_tgid_vnr(p),
				   task_pid_vnr(p), ux, p->comm);
	}
	rcu_read_unlock();
	return 0;
}

static int ux_task_open(struct inode *inode, struct file *f)
{
	return single_open(f, ux_task_show, NULL);
}

static const struct file_operations ux_task_fops = {
	.owner		= THIS_MODULE,
	.open		= ux_task_open,
	.read		= seq_read,
	.write		= ux_task_write,
	.llseek		= seq_lseek,
	.release	= single_release,
	.unlocked_ioctl	= ux_task_ioctl,
#ifdef CONFIG_COMPAT
	.compat_ioctl	= ux_task_compat,
#endif
};

static const struct file_operations ux_task_app_fops = {
	.owner		= THIS_MODULE,
	.unlocked_ioctl	= ux_task_app_ioctl,
#ifdef CONFIG_COMPAT
	.compat_ioctl	= ux_task_app_compat,
#endif
};

static const struct file_operations im_flag_fops = {
	.owner	= THIS_MODULE,
	.write	= im_flag_write,
};

static const struct file_operations im_flag_app_fops = {
	.owner	= THIS_MODULE,
	.write	= im_flag_app_write,
};

static int __init oplus_ux_init(void)
{
	struct proc_dir_entry *top = proc_mkdir("oplus_scheduler", NULL);
	struct proc_dir_entry *dir = top ? proc_mkdir("sched_assist", top) : NULL;

	if (!dir)
		return -ENOMEM;
	proc_create("ux_task", 0666, dir, &ux_task_fops);
	proc_create("ux_task_app", 0666, dir, &ux_task_app_fops);
	proc_create("im_flag", 0666, dir, &im_flag_fops);
	proc_create("im_flag_app", 0666, dir, &im_flag_app_fops);
	return 0;
}
late_initcall(oplus_ux_init);
