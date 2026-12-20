/* SPDX-License-Identifier: GPL-2.0 */
/*
 * HyOS990: per-thread boost behind the Xiaomi QoS device (drivers/xiaomi/xr_fbt). HyperOS marks the
 * threads that draw an animation; the Exynos Mobile Scheduler hooks below act on the mark.
 */
#ifndef _LINUX_HYOS_QOS_H
#define _LINUX_HYOS_QOS_H

#include <linux/cpumask.h>
#include <linux/sched.h>

/* android.urm.QosLevelV2: 8 CRITICAL_ANIM, 9 CRITICAL_DRAW_FOCUS, 10 CRITICAL_COMP */
#define HYOS_QOS_BOOST_LEVEL	8
#define HYOS_QOS_COMP_LEVEL	10

#ifdef CONFIG_HYOS_XR_FBT
extern bool hyos_qos_enabled;
extern int hyos_qos_task_boost;
extern int hyos_qos_freq_boost;
extern bool hyos_qos_prefer_fast;
extern bool hyos_qos_preempt;
extern struct cpumask hyos_qos_fast_cpus;

/* 0 for a thread that is not boosted; a higher level goes first. */
static inline unsigned int hyos_qos_level(struct task_struct *p)
{
	unsigned int level = READ_ONCE(p->hyos_qos);

	return unlikely(level >= HYOS_QOS_BOOST_LEVEL) && READ_ONCE(hyos_qos_enabled) ? level : 0;
}

static inline bool hyos_qos_boosted(struct task_struct *p)
{
	return hyos_qos_level(p) != 0;
}

/* Threads that draw: not the compositor, which runs on every frame of everything. */
static inline bool hyos_qos_drawing(struct task_struct *p)
{
	unsigned int level = hyos_qos_level(p);

	return level && level < HYOS_QOS_COMP_LEVEL;
}
#else
#define hyos_qos_task_boost	0
#define hyos_qos_freq_boost	0
#define hyos_qos_prefer_fast	false
#define hyos_qos_preempt	false
#define hyos_qos_fast_cpus	(*cpu_possible_mask)
static inline unsigned int hyos_qos_level(struct task_struct *p) { return 0; }
static inline bool hyos_qos_boosted(struct task_struct *p) { return false; }
static inline bool hyos_qos_drawing(struct task_struct *p) { return false; }
#endif

#endif
