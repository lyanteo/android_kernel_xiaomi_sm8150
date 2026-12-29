// SPDX-License-Identifier: GPL-2.0-only
/*
 * SchedTune cgroup interface on top of WALT and uclamp.
 *
 * Android 10 userspace (libprocessgroup, init.target.rc and the QTI perf HAL)
 * steers foreground tasks through the "schedtune" controller, which 5.4 no
 * longer has. Without it every request lands in a plain file on tmpfs and the
 * app on screen is scheduled like any background task. This provides the same
 * files and maps them to what the 5.4 scheduler already implements:
 *
 *  schedtune.boost                    utilization floor (uclamp min)
 *  schedtune.prefer_idle              latency sensitive wakeup placement
 *  schedtune.colocate                 default related thread group
 *  schedtune.sched_boost_no_override  keep sched_boost under conservative boost
 */
#include "qc_vas.h"
#include <linux/cgroup.h>
#include <linux/slab.h>

struct schedtune {
	struct cgroup_subsys_state css;
	struct list_head list;
	int boost;
	unsigned int uclamp_min;
	bool prefer_idle;
	bool colocate;
	bool colocate_update_disabled;
	bool sched_boost_no_override;
	bool sched_boost_enabled;
};

static struct schedtune root_schedtune = {
	.sched_boost_enabled = true,
};
static LIST_HEAD(schedtune_groups);
static DEFINE_SPINLOCK(schedtune_lock);
static bool schedtune_overridden;

static inline struct schedtune *css_st(struct cgroup_subsys_state *css)
{
	return css ? container_of(css, struct schedtune, css) : NULL;
}

/* Must be called under rcu_read_lock() */
static inline struct schedtune *task_schedtune(struct task_struct *p)
{
	return css_st(task_css(p, schedtune_cgrp_id));
}

#define SCHEDTUNE_TASK_GET(name, type, field, fallback)			\
type name(struct task_struct *p)					\
{									\
	struct schedtune *st;						\
	type ret = fallback;						\
									\
	rcu_read_lock();						\
	st = task_schedtune(p);						\
	if (st)								\
		ret = READ_ONCE(st->field);				\
	rcu_read_unlock();						\
									\
	return ret;							\
}

SCHEDTUNE_TASK_GET(schedtune_task_uclamp_min, unsigned int, uclamp_min, 0)
SCHEDTUNE_TASK_GET(schedtune_prefer_idle, bool, prefer_idle, false)
SCHEDTUNE_TASK_GET(schedtune_task_colocated, bool, colocate, false)
SCHEDTUNE_TASK_GET(schedtune_sched_boost, bool, sched_boost_enabled, true)

/* Conservative boost only applies to the groups that opted in */
void schedtune_override_sched_boost(bool override)
{
	struct schedtune *st;
	unsigned long flags;

	spin_lock_irqsave(&schedtune_lock, flags);
	schedtune_overridden = override;
	list_for_each_entry(st, &schedtune_groups, list)
		WRITE_ONCE(st->sched_boost_enabled,
			   !override || st->sched_boost_no_override);
	spin_unlock_irqrestore(&schedtune_lock, flags);
}

static s64 boost_read(struct cgroup_subsys_state *css, struct cftype *cft)
{
	return css_st(css)->boost;
}

static int boost_write(struct cgroup_subsys_state *css, struct cftype *cft,
		       s64 boost)
{
	struct schedtune *st = css_st(css);
	unsigned int min;

	if (boost < -100 || boost > 100)
		return -EINVAL;

	/* A negative boost only means "no boost" here, tasks are never capped */
	min = boost > 0 ? boost * SCHED_CAPACITY_SCALE / 100 : 0;
	st->boost = boost;
	if (READ_ONCE(st->uclamp_min) == min)
		return 0;

	WRITE_ONCE(st->uclamp_min, min);
	uclamp_refresh_css_tasks(css);
	return 0;
}

static u64 prefer_idle_read(struct cgroup_subsys_state *css, struct cftype *cft)
{
	return css_st(css)->prefer_idle;
}

static int prefer_idle_write(struct cgroup_subsys_state *css,
			     struct cftype *cft, u64 val)
{
	WRITE_ONCE(css_st(css)->prefer_idle, !!val);
	return 0;
}

static u64 colocate_read(struct cgroup_subsys_state *css, struct cftype *cft)
{
	return css_st(css)->colocate;
}

static int colocate_write(struct cgroup_subsys_state *css, struct cftype *cft,
			  u64 val)
{
	struct schedtune *st = css_st(css);

	/* Tasks are only synced on attach, so this can be set up just once */
	if (st->colocate_update_disabled)
		return -EPERM;

	WRITE_ONCE(st->colocate, !!val);
	st->colocate_update_disabled = true;
	return 0;
}

static u64 no_override_read(struct cgroup_subsys_state *css, struct cftype *cft)
{
	return css_st(css)->sched_boost_no_override;
}

static int no_override_write(struct cgroup_subsys_state *css,
			     struct cftype *cft, u64 val)
{
	struct schedtune *st = css_st(css);
	unsigned long flags;

	spin_lock_irqsave(&schedtune_lock, flags);
	st->sched_boost_no_override = !!val;
	WRITE_ONCE(st->sched_boost_enabled, !schedtune_overridden || !!val);
	spin_unlock_irqrestore(&schedtune_lock, flags);
	return 0;
}

static struct cftype files[] = {
	{
		.name = "boost",
		.read_s64 = boost_read,
		.write_s64 = boost_write,
	},
	{
		.name = "prefer_idle",
		.read_u64 = prefer_idle_read,
		.write_u64 = prefer_idle_write,
	},
	{
		.name = "colocate",
		.read_u64 = colocate_read,
		.write_u64 = colocate_write,
	},
	{
		.name = "sched_boost_no_override",
		.read_u64 = no_override_read,
		.write_u64 = no_override_write,
	},
	{ }	/* terminate */
};

static void schedtune_attach(struct cgroup_taskset *tset)
{
	struct cgroup_subsys_state *css;
	struct task_struct *task;

	cgroup_taskset_for_each(task, css, tset)
		sync_cgroup_colocation(task, css_st(css)->colocate);
}

static struct cgroup_subsys_state *
schedtune_css_alloc(struct cgroup_subsys_state *parent_css)
{
	struct schedtune *st;

	if (!parent_css)
		return &root_schedtune.css;

	/* Groups are independent of each other, nesting has no meaning */
	if (parent_css != &root_schedtune.css)
		return ERR_PTR(-EINVAL);

	st = kzalloc(sizeof(*st), GFP_KERNEL);
	if (!st)
		return ERR_PTR(-ENOMEM);

	INIT_LIST_HEAD(&st->list);
	return &st->css;
}

static int schedtune_css_online(struct cgroup_subsys_state *css)
{
	struct schedtune *st = css_st(css);
	unsigned long flags;

	spin_lock_irqsave(&schedtune_lock, flags);
	st->sched_boost_enabled = !schedtune_overridden;
	list_add_tail(&st->list, &schedtune_groups);
	spin_unlock_irqrestore(&schedtune_lock, flags);
	return 0;
}

static void schedtune_css_offline(struct cgroup_subsys_state *css)
{
	unsigned long flags;

	spin_lock_irqsave(&schedtune_lock, flags);
	list_del_init(&css_st(css)->list);
	spin_unlock_irqrestore(&schedtune_lock, flags);
}

static void schedtune_css_free(struct cgroup_subsys_state *css)
{
	struct schedtune *st = css_st(css);

	if (st != &root_schedtune)
		kfree(st);
}

struct cgroup_subsys schedtune_cgrp_subsys = {
	.css_alloc	= schedtune_css_alloc,
	.css_online	= schedtune_css_online,
	.css_offline	= schedtune_css_offline,
	.css_free	= schedtune_css_free,
	.attach		= schedtune_attach,
	.legacy_cftypes	= files,
	.early_init	= 1,
};
