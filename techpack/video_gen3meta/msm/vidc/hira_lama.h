/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * The Android 10/11 vendor libraries of this phone (libOmxVenc, libOmxVdec)
 * were built for the 4.14 msm_vidc driver. Its private controls, control
 * values and buffer flags have other numbers than the ones used here. This
 * file translates them at the ioctl boundary, the driver itself is unchanged.
 *
 * hira_lama bit 0: encoder. Only instances that set V4L2_CID_MPEG_VIDEO_HEADER_MODE
 *                  are translated: every 4.14 encoder library does that right
 *                  after open and this driver never had that control.
 * hira_lama bit 1: decoder. Only instances that use VIDIOC_S_EXT_CTRLS: the
 *                  4.14 library sets the conceal color that way right after
 *                  open and this driver never had that call.
 *
 * The Codec2 library (libqcodec2) of the 4.14 vendors does neither. It uses
 * VIDIOC_G_EXT_CTRLS to announce its minimum buffer count, for both kinds of
 * sessions and before anything else that matters, so that call marks the
 * instance too. The 4.14 driver accepted it and ignored the content.
 */
#ifndef _HIRA_LAMA_H_
#define _HIRA_LAMA_H_

static int hira_lama = 3;
module_param(hira_lama, int, 0644);

/* controls of the 4.14 driver, relative to V4L2_CID_MPEG_MSM_VIDC_BASE */
#define LAMA(x)			(V4L2_CID_MPEG_MSM_VIDC_BASE + (x))
#define LAMA_STREAM_FORMAT	LAMA(0x02)
#define LAMA_PICTYPE_DEC_MODE	LAMA(0x00)
#define LAMA_FRAME_RATE		LAMA(0x04)
#define LAMA_NUM_P_FRAMES	LAMA(0x06)
#define LAMA_NUM_B_FRAMES	LAMA(0x07)
#define LAMA_REQUEST_IFRAME	LAMA(0x08)
#define LAMA_IR_CYCLIC		LAMA(0x0c)
#define LAMA_SECURE		LAMA(0x10)
#define LAMA_EXTRADATA		LAMA(0x11)
#define LAMA_STREAM_OUTPUT_MODE	LAMA(0x16)
#define LAMA_HIER_P_LAYERS	LAMA(0x1e)
#define LAMA_HEVC_PROFILE	LAMA(0x28)
#define LAMA_HEVC_TIER_LEVEL	LAMA(0x29)
#define LAMA_MAX_HIERP_LAYERS	LAMA(0x2e)
#define LAMA_SAR_WIDTH		LAMA(0x30)
#define LAMA_SAR_HEIGHT		LAMA(0x31)
#define LAMA_BLUR_WIDTH		LAMA(0x39)
#define LAMA_BLUR_HEIGHT	LAMA(0x3a)
#define LAMA_VP9_PROFILE	LAMA(0x42)
#define LAMA_I_FRAME_QP		LAMA(0x63)
#define LAMA_P_FRAME_QP		LAMA(0x64)
#define LAMA_B_FRAME_QP		LAMA(0x65)
#define LAMA_I_FRAME_QP_MIN	LAMA(0x66)
#define LAMA_B_FRAME_QP_MIN	LAMA(0x68)
#define LAMA_I_FRAME_QP_MAX	LAMA(0x69)
#define LAMA_B_FRAME_QP_MAX	LAMA(0x6b)
#define LAMA_FLIP		LAMA(0x73)
#define LAMA_HDR_INFO		LAMA(0x74)
#define LAMA_RGB_PRIMARY_00	LAMA(0x75)
#define LAMA_MAX_FLL		LAMA(0x80)
#define LAMA_FRAME_QUALITY	LAMA(0x81)
#define LAMA_IMG_GRID_ENABLE	LAMA(0x82)
#define LAMA_BITRATE_SAVINGS	LAMA(0x83)
#define LAMA_ROI_TYPE		LAMA(0x84)

/* reserved words of the first plane */
#define LAMA_INPUT_TAG		5
#define LAMA_OUTPUT_TAG		6

#define LAMA_BUF_CODECCONFIG	0x00020000
#define LAMA_BUF_EOSEQ		0x00040000
#define LAMA_BUF_DECODEONLY	0x00200000
#define LAMA_BUF_CORRUPT	0x00400000
#define LAMA_BUF_EOS		0x02000000
#define LAMA_BUF_READONLY	0x04000000
#define LAMA_BUF_PERF_MODE	0x20000000
#define LAMA_BUF_IDRFRAME	0x80000000

/* these controls have the same number and meaning in both drivers */
static bool hira_lama_sama(u32 id)
{
	switch (id) {
	case V4L2_CID_MPEG_VIDC_VIDEO_INTRA_REFRESH_RANDOM:
	case V4L2_CID_MPEG_VIDC_VIDEO_AU_DELIMITER:
	case V4L2_CID_MPEG_VIDC_VIDEO_VUI_TIMING_INFO:
	case V4L2_CID_MPEG_VIDC_VIDEO_VP8_PROFILE_LEVEL:
	case V4L2_CID_MPEG_VIDC_VIDEO_LTRCOUNT:
	case V4L2_CID_MPEG_VIDC_VIDEO_USELTRFRAME:
	case V4L2_CID_MPEG_VIDC_VIDEO_MARKLTRFRAME:
	case V4L2_CID_MPEG_VIDC_VIDEO_VPX_ERROR_RESILIENCE:
	case V4L2_CID_MPEG_VIDC_VIDEO_BASELAYER_ID:
	case V4L2_CID_MPEG_VIDC_VIDEO_PRIORITY:
	case V4L2_CID_MPEG_VIDC_VIDEO_OPERATING_RATE:
	case V4L2_CID_MPEG_VIDC_VIDEO_VPE_CSC:
	case V4L2_CID_MPEG_VIDC_VIDEO_LOWLATENCY_MODE:
	case V4L2_CID_MPEG_VIDC_VIDEO_COLOR_SPACE:
	case V4L2_CID_MPEG_VIDC_VIDEO_FULL_RANGE:
	case V4L2_CID_MPEG_VIDC_VIDEO_TRANSFER_CHARS:
	case V4L2_CID_MPEG_VIDC_VIDEO_MATRIX_COEFFS:
	case V4L2_CID_MPEG_VIDC_VIDEO_VPE_CSC_CUSTOM_MATRIX:
		return true;
	}
	return false;
}

static int hira_lama_set(struct msm_vidc_inst *inst, u32 id, s32 value)
{
	struct v4l2_control c = { .id = id, .value = value };

	return msm_comm_s_ctrl(inst, &c);
}

static int hira_lama_bitrate_mode(struct msm_vidc_inst *inst, s32 value)
{
	/* 4.14: VBR, CBR, MBR, off, CBR_VFR, MBR_VFR, CQ */
	static const s8 mode[] = {
		V4L2_MPEG_VIDEO_BITRATE_MODE_VBR,
		V4L2_MPEG_VIDEO_BITRATE_MODE_CBR,
		V4L2_MPEG_VIDEO_BITRATE_MODE_MBR,
		-1,
		V4L2_MPEG_VIDEO_BITRATE_MODE_CBR_VFR,
		V4L2_MPEG_VIDEO_BITRATE_MODE_MBR_VFR,
		V4L2_MPEG_VIDEO_BITRATE_MODE_CQ,
	};
	int rc;

	if (value < 0 || value >= ARRAY_SIZE(mode))
		return -EINVAL;
	if (mode[value] < 0)
		return hira_lama_set(inst, V4L2_CID_MPEG_VIDEO_FRAME_RC_ENABLE, 0);
	rc = hira_lama_set(inst, V4L2_CID_MPEG_VIDEO_FRAME_RC_ENABLE, 1);
	return rc ? rc : hira_lama_set(inst, V4L2_CID_MPEG_VIDEO_BITRATE_MODE,
				       mode[value]);
}

static int hira_lama_extradata(struct msm_vidc_inst *inst, s32 value)
{
	switch (value) {
	case 0:
		value = EXTRADATA_NONE;
		break;
	case 13:	/* INPUT_CROP */
		value = EXTRADATA_ENC_INPUT_CROP;
		break;
	case 20:	/* LTR */
		value = EXTRADATA_ADVANCED;
		break;
	case 23:	/* HDR10PLUS_METADATA */
		value = EXTRADATA_ENC_INPUT_HDR10PLUS;
		break;
	case 24:	/* ROI_QP */
		value = EXTRADATA_ENC_INPUT_ROI;
		break;
	case 32:	/* ENC_FRAME_QP */
		value = EXTRADATA_ENC_FRAME_QP;
		break;
	default:
		return -ENOTSUPP;
	}
	return hira_lama_set(inst, V4L2_CID_MPEG_VIDC_VIDEO_EXTRADATA, value);
}

/* three controls of 8 bits each became one packed control: I, P, B */
static int hira_lama_qp(struct msm_vidc_inst *inst, u32 id, int i, s32 value)
{
	u32 *qp = id == V4L2_CID_MPEG_VIDEO_HEVC_MIN_QP ?
		&inst->hira_qp_min : &inst->hira_qp_max;

	if (value < 0 || value > 0xff)
		return -EINVAL;
	*qp &= ~(0xff << (i * 8));
	*qp |= value << (i * 8);
	return hira_lama_set(inst, id, *qp);
}

static int hira_lama_s_ctrl(struct msm_vidc_inst *inst, u32 id, s32 value)
{
	int rc;

	if (id < V4L2_CID_MPEG_MSM_VIDC_BASE) {
		switch (id) {
		case V4L2_CID_MPEG_VIDEO_HEADER_MODE:
			return hira_lama_set(inst,
				V4L2_CID_MPEG_VIDEO_PREPEND_SPSPPS_TO_IDR,
				value == V4L2_MPEG_VIDEO_HEADER_MODE_JOINED_WITH_1ST_FRAME);
		case V4L2_CID_MPEG_VIDEO_BITRATE_MODE:
			return hira_lama_bitrate_mode(inst, value);
		case V4L2_CID_MPEG_VIDEO_BITRATE_PEAK:
		case V4L2_CID_MPEG_VIDEO_FRAME_RC_ENABLE:
			return 0;
		case V4L2_CID_MPEG_VIDEO_H264_LEVEL:
			/* 18 was "unknown": let the firmware pick */
			if (value == 18)
				return 0;
			if (value > 18)
				value--;
			break;
		}
		return hira_lama_set(inst, id, value);
	}
	if (hira_lama_sama(id))
		return hira_lama_set(inst, id, value);

	if (id >= LAMA_I_FRAME_QP_MIN && id <= LAMA_B_FRAME_QP_MIN)
		return hira_lama_qp(inst, V4L2_CID_MPEG_VIDEO_HEVC_MIN_QP,
				    id - LAMA_I_FRAME_QP_MIN, value);
	if (id >= LAMA_I_FRAME_QP_MAX && id <= LAMA_B_FRAME_QP_MAX)
		return hira_lama_qp(inst, V4L2_CID_MPEG_VIDEO_HEVC_MAX_QP,
				    id - LAMA_I_FRAME_QP_MAX, value);
	if (id >= LAMA_RGB_PRIMARY_00 && id <= LAMA_MAX_FLL)
		/* same order as enum msm_vidc_hdr_info_types */
		return hira_lama_set(inst, V4L2_CID_MPEG_VIDC_VENC_HDR_INFO,
			(s32)((id - LAMA_RGB_PRIMARY_00) << 28 | (value & 0xfffffff)));

	switch (id) {
	case LAMA_STREAM_FORMAT:
		return hira_lama_set(inst,
			V4L2_CID_MPEG_VIDEO_HEVC_SIZE_OF_LENGTH_FIELD,
			value == V4L2_MPEG_VIDC_VIDEO_NAL_FORMAT_FOUR_BYTE_LENGTH ?
				V4L2_MPEG_VIDEO_HEVC_SIZE_4 : V4L2_MPEG_VIDEO_HEVC_SIZE_0);
	case LAMA_FRAME_RATE:
		return hira_lama_set(inst, V4L2_CID_MPEG_VIDC_VIDEO_FRAME_RATE, value);
	case LAMA_NUM_P_FRAMES:
		return hira_lama_set(inst, V4L2_CID_MPEG_VIDEO_GOP_SIZE,
				     min_t(s32, value, 0xFFFFFFF /* MAX_GOP */));
	case LAMA_NUM_B_FRAMES:
		return hira_lama_set(inst, V4L2_CID_MPEG_VIDEO_B_FRAMES, value);
	case LAMA_REQUEST_IFRAME:
		return hira_lama_set(inst, V4L2_CID_MPEG_VIDEO_FORCE_KEY_FRAME, 1);
	case LAMA_IR_CYCLIC:
		return hira_lama_set(inst, V4L2_CID_MPEG_VIDEO_CYCLIC_INTRA_REFRESH_MB, value);
	case LAMA_SECURE:
		return hira_lama_set(inst, V4L2_CID_MPEG_VIDC_VIDEO_SECURE, 1);
	case LAMA_EXTRADATA:
		return hira_lama_extradata(inst, value);
	case LAMA_HIER_P_LAYERS:
		return hira_lama_set(inst, V4L2_CID_MPEG_VIDEO_HEVC_HIER_CODING_LAYER, value);
	case LAMA_MAX_HIERP_LAYERS:
		return hira_lama_set(inst,
			V4L2_CID_MPEG_VIDC_VIDEO_HEVC_MAX_HIER_CODING_LAYER, value);
	case LAMA_HEVC_PROFILE:
		/* 4.14: main, main10, main still picture */
		if (value)
			value = value == 1 ? V4L2_MPEG_VIDEO_HEVC_PROFILE_MAIN_10 :
				V4L2_MPEG_VIDEO_HEVC_PROFILE_MAIN_STILL_PICTURE;
		return hira_lama_set(inst, V4L2_CID_MPEG_VIDEO_HEVC_PROFILE, value);
	case LAMA_HEVC_TIER_LEVEL:
		/* 4.14: level * 2 + tier, 26 is "unknown" */
		if (value < 0 || value >= 26)
			return 0;
		inst->level = 0;	/* the tier is or-ed into it */
		rc = hira_lama_set(inst, V4L2_CID_MPEG_VIDEO_HEVC_LEVEL, value / 2);
		return rc ? rc : hira_lama_set(inst, V4L2_CID_MPEG_VIDEO_HEVC_TIER,
			value & 1 ? V4L2_MPEG_VIDEO_HEVC_TIER_HIGH :
				V4L2_MPEG_VIDEO_HEVC_TIER_MAIN);
	case LAMA_SAR_WIDTH:
		return hira_lama_set(inst, V4L2_CID_MPEG_VIDEO_H264_VUI_EXT_SAR_WIDTH, value);
	case LAMA_SAR_HEIGHT:
		return hira_lama_set(inst, V4L2_CID_MPEG_VIDEO_H264_VUI_EXT_SAR_HEIGHT, value);
	case LAMA_I_FRAME_QP:
		return hira_lama_set(inst, V4L2_CID_MPEG_VIDEO_HEVC_I_FRAME_QP, value);
	case LAMA_P_FRAME_QP:
		return hira_lama_set(inst, V4L2_CID_MPEG_VIDEO_HEVC_P_FRAME_QP, value);
	case LAMA_B_FRAME_QP:
		return hira_lama_set(inst, V4L2_CID_MPEG_VIDEO_HEVC_B_FRAME_QP, value);
	case LAMA_FLIP:
		rc = hira_lama_set(inst, V4L2_CID_HFLIP, !!(value & 1));
		return rc ? rc : hira_lama_set(inst, V4L2_CID_VFLIP, !!(value & 2));
	case LAMA_FRAME_QUALITY:
		return hira_lama_set(inst, V4L2_CID_MPEG_VIDC_COMPRESSION_QUALITY, value);
	case LAMA_IMG_GRID_ENABLE:
		return hira_lama_set(inst, V4L2_CID_MPEG_VIDC_IMG_GRID_SIZE,
				     value ? HEIC_GRID_DIMENSION : 0);
	case LAMA_BITRATE_SAVINGS:
		return hira_lama_set(inst, V4L2_CID_MPEG_VIDC_VENC_BITRATE_SAVINGS,
			value ? V4L2_MPEG_VIDC_VIDEO_BRS_ENABLE_ALL :
				V4L2_MPEG_VIDC_VIDEO_BRS_DISABLE);
	case LAMA_ROI_TYPE:
		return hira_lama_set(inst, V4L2_CID_MPEG_VIDC_VIDEO_ROI_TYPE, value);
	}
	/* hints without a counterpart: IDR period, bitrate type, blur, I frame size, ... */
	s_vpr_h(inst->sid, "4.14 control %#x value %d ignored\n", id, value);
	return 0;
}

static int hira_lama_s_ctrl_dec(struct msm_vidc_inst *inst, u32 id, s32 value)
{
	switch (id) {
	case LAMA_PICTYPE_DEC_MODE:
	case LAMA_STREAM_OUTPUT_MODE:	/* s_fmt picks the mode on its own here */
		return 0;
	case LAMA_EXTRADATA:
		/* one control per kind became one mask, the default has them all */
		return hira_lama_set(inst, id, value ? EXTRADATA_DEFAULT : EXTRADATA_NONE);
	}
	return hira_lama_set(inst, id, value);
}

/* mark the instance as a client of the 4.14 interface */
static bool hira_lama_mark(struct msm_vidc_inst *inst)
{
	bool enc = inst->session_type == MSM_VIDC_ENCODER;

	if (inst->hira_lama)
		return true;
	if (!(hira_lama & (enc ? 1 : 2)))
		return false;
	if (enc) {
		inst->hira_qp_min = 0;
		inst->hira_qp_max = 51 << 16 | 51 << 8 | 51;
	}
	inst->hira_lama = true;
	return true;
}

static bool hira_lama_enc(struct msm_vidc_inst *inst, u32 id)
{
	if (!inst || inst->session_type != MSM_VIDC_ENCODER)
		return false;
	/* this driver has no buffer size limit for encoders, Codec2 sets it first */
	if (id == V4L2_CID_MPEG_VIDEO_HEADER_MODE ||
	    id == V4L2_CID_MPEG_VIDC_VIDEO_BUFFER_SIZE_LIMIT)
		hira_lama_mark(inst);
	return inst->hira_lama;
}

static u32 hira_lama_id(u32 id)
{
	switch (id) {
	case LAMA_FRAME_RATE:
		return V4L2_CID_MPEG_VIDC_VIDEO_FRAME_RATE;
	case LAMA_NUM_B_FRAMES:
		return V4L2_CID_MPEG_VIDEO_B_FRAMES;
	case LAMA_HIER_P_LAYERS:
		return V4L2_CID_MPEG_VIDEO_HEVC_HIER_CODING_LAYER;
	case LAMA_HEVC_PROFILE:
		return V4L2_CID_MPEG_VIDEO_HEVC_PROFILE;
	case LAMA_HEVC_TIER_LEVEL:
		return V4L2_CID_MPEG_VIDEO_HEVC_LEVEL;
	case LAMA_ROI_TYPE:
		return V4L2_CID_MPEG_VIDC_VIDEO_ROI_TYPE;
	case LAMA_VP9_PROFILE:
		return V4L2_CID_MPEG_VIDEO_VP9_PROFILE;
	case V4L2_CID_MPEG_VIDEO_BITRATE_PEAK:
		return V4L2_CID_MPEG_VIDEO_BITRATE;
	}
	return id;
}

static int hira_lama_queryctrl(struct msm_vidc_inst *inst, struct v4l2_queryctrl *q)
{
	u32 id = q->id, mask;
	int rc;

	if (id == LAMA_BLUR_WIDTH || id == LAMA_BLUR_HEIGHT) {
		q->minimum = q->maximum = q->default_value = 0;
		return 0;
	}
	q->id = hira_lama_id(id);
	rc = msm_vidc_query_ctrl(inst, q);
	q->id = id;
	if (rc)
		return rc;
	switch (id) {
	case V4L2_CID_MPEG_VIDEO_H264_LEVEL:
		if (q->maximum >= 18)
			q->maximum++;
		break;
	case LAMA_HEVC_PROFILE:
		mask = q->flags;
		q->flags = (mask & 1) | (mask & 4) >> 1 | (mask & 2) << 1;
		break;
	case LAMA_VP9_PROFILE:
		/* 4.14: unused, profile 0, profile 2 */
		q->flags = (q->flags & 1) << 1 | (q->flags & 4);
		break;
	case LAMA_HEVC_TIER_LEVEL:
		q->maximum = q->maximum * 2 + 1;
		break;
	case LAMA_FRAME_RATE:
	case V4L2_CID_MPEG_VIDC_VIDEO_OPERATING_RATE:
		q->minimum >>= 16;
		q->maximum >>= 16;
		break;
	}
	return 0;
}

static int hira_lama_s_parm(struct msm_vidc_inst *inst, struct v4l2_streamparm *a)
{
	struct v4l2_fract *t = &a->parm.output.timeperframe;
	u32 fps;

	if (!t->numerator || !t->denominator)
		return -EINVAL;
	fps = t->denominator / t->numerator;
	/* 14.x, 23.x, 29.x, 59.x: same rounding as the 4.14 driver */
	if (fps % 15 == 14 || fps % 24 == 23)
		fps++;
	else if (fps > 1 && (fps % 24 == 1 || fps % 15 == 1))
		fps--;
	if (!fps || fps > MAXIMUM_FPS)
		return -EINVAL;
	/* decoders only used it to scale the clocks, which happens on its own here */
	if (inst->session_type != MSM_VIDC_ENCODER)
		return 0;
	return hira_lama_set(inst, V4L2_CID_MPEG_VIDC_VIDEO_FRAME_RATE, fps << 16);
}

static bool hira_lama_buf(struct msm_vidc_inst *inst)
{
	return inst && inst->hira_lama;
}

static void hira_lama_qbuf(struct msm_vidc_inst *inst, struct v4l2_buffer *b)
{
	u32 f = b->flags, i;

	/*
	 * The library fills bytesused with the 4.14 frame size, which always
	 * reserved room for interlaced content. The size this driver reports
	 * is smaller for big frames, so vb2 would refuse the buffer. The
	 * picture itself fits in both.
	 */
	if (inst->session_type == MSM_VIDC_ENCODER && b->type == INPUT_MPLANE)
		for (i = 0; i < b->length && i < VIDEO_MAX_PLANES; i++)
			b->m.planes[i].bytesused = min(b->m.planes[i].bytesused,
						       b->m.planes[i].length);

	if (inst->hira_c2 && b->index < VIDEO_MAX_FRAME) {
		u32 *r = b->m.planes[0].reserved;

		if (b->type == INPUT_MPLANE) {
			inst->hira_in_tag[b->index] = r[LAMA_INPUT_TAG];
			r[MSM_VIDC_INPUT_TAG_1] = r[LAMA_INPUT_TAG];
			r[MSM_VIDC_INPUT_TAG_2] = 0;
		} else {
			inst->hira_out_tag[b->index] = r[LAMA_OUTPUT_TAG];
		}
	}

	b->flags &= ~(LAMA_BUF_CODECCONFIG | LAMA_BUF_EOSEQ | LAMA_BUF_DECODEONLY |
		      LAMA_BUF_CORRUPT | LAMA_BUF_EOS | LAMA_BUF_READONLY |
		      LAMA_BUF_PERF_MODE | LAMA_BUF_IDRFRAME);
	if (f & LAMA_BUF_CODECCONFIG)
		b->flags |= V4L2_BUF_FLAG_CODECCONFIG;
	if (f & LAMA_BUF_EOS)
		b->flags |= V4L2_BUF_FLAG_EOS;
	if (f & LAMA_BUF_PERF_MODE)
		b->flags |= V4L2_BUF_FLAG_PERF_MODE;
}

static void hira_lama_dqbuf(struct msm_vidc_inst *inst, struct v4l2_buffer *b)
{
	u32 f = b->flags;

	/*
	 * Codec2 finds the frame that belongs to a buffer by its tag. The tags
	 * have another place in the reserved words than here, and there were
	 * tags of the output buffers too.
	 */
	if (inst->hira_c2 && b->index < VIDEO_MAX_FRAME) {
		u32 *r = b->m.planes[0].reserved;

		if (b->type == INPUT_MPLANE) {
			r[LAMA_INPUT_TAG] = inst->hira_in_tag[b->index];
			r[LAMA_OUTPUT_TAG] = 0;
		} else {
			r[LAMA_INPUT_TAG] = r[MSM_VIDC_INPUT_TAG_1];
			r[LAMA_OUTPUT_TAG] = inst->hira_out_tag[b->index];
		}
		r[3] = 0;	/* mark data and mark target */
		r[4] = 0;
	} else
	/* the library takes a crop from here if the extradata has none */
	if (inst->session_type == MSM_VIDC_DECODER && b->type == OUTPUT_MPLANE)
		memset(&b->m.planes[0].reserved[MSM_VIDC_COMP_RATIO], 0,
		       6 * sizeof(b->m.planes[0].reserved[0]));

	b->flags &= ~(V4L2_BUF_FLAG_CODECCONFIG | V4L2_BUF_FLAG_END_OF_SUBFRAME |
		      V4L2_BUF_FLAG_DATA_CORRUPT | V4L2_BUF_FLAG_EOS |
		      V4L2_BUF_FLAG_READONLY | V4L2_BUF_FLAG_PERF_MODE |
		      V4L2_BUF_FLAG_CVPMETADATA_SKIP);
	if (f & V4L2_BUF_FLAG_CODECCONFIG)
		b->flags |= LAMA_BUF_CODECCONFIG;
	if (f & V4L2_BUF_FLAG_EOS)
		b->flags |= LAMA_BUF_EOS;
	if (f & V4L2_BUF_FLAG_DATA_CORRUPT)
		b->flags |= LAMA_BUF_CORRUPT;
	if (f & V4L2_BUF_FLAG_READONLY)
		b->flags |= LAMA_BUF_READONLY;
}

#endif
