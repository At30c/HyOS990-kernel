// SPDX-License-Identifier: GPL-2.0
/*
 * HyOS990: /dev/xr_fbt, the thread QoS device of HyperOS, on the Samsung EMS scheduler.
 *
 * SchedBoostService (system_server) marks the threads that draw an animation through libxqos, which
 * sends one ioctl per thread. Without the device the library drops every request. The interface was
 * read from the ioctl numbers and arguments of libxqos.so and from the constants of
 * android.urm.QosLevelV2; this is not Xiaomi code.
 *
 * The driver only stores the level in the task. The scheduler hooks (include/linux/hyos_qos.h) give
 * a marked thread the fast cores when they have room and wakeup preemption over lower levels; the
 * drawing levels (8 and 9) also get a util margin and a higher frequency on the core where they are
 * queued. It stays a normal CFS thread: one
 * that never sleeps cannot starve the others.
 */
#include <linux/arch_topology.h>
#include <linux/capability.h>
#include <linux/hyos_qos.h>
#include <linux/ioctl.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/rcupdate.h>
#include <linux/sched/signal.h>
#include <linux/uaccess.h>

#define XR_FBT_LEVEL_MASK	0xf
#define XR_FBT_LEVEL_MAX	10

struct xr_fbt_qos {
	__u32 mask;	/* level in bits 0-3, scheduling type in 4-5, thread group in 6-7 */
	__s32 tid;
};

struct xr_fbt_flag {
	__u32 enable;
	__s32 tid;
};

#define XR_FBT_SET_QOS		_IOW('x', 7, struct xr_fbt_qos)
#define XR_FBT_GET_QOS		_IOWR('x', 9, struct xr_fbt_qos)
#define XR_FBT_ASYNC_BINDER	_IOW('x', 11, struct xr_fbt_flag)

bool hyos_qos_enabled __read_mostly = true;
int hyos_qos_task_boost __read_mostly = 60;
int hyos_qos_freq_boost __read_mostly = 60;
bool hyos_qos_prefer_fast __read_mostly = true;
bool hyos_qos_preempt __read_mostly = true;
struct cpumask hyos_qos_fast_cpus __read_mostly;
static atomic_t boosts = ATOMIC_INIT(0);

static int percent_set(const char *val, const struct kernel_param *kp)
{
	return param_set_uint_minmax(val, kp, 0, 100);
}

static const struct kernel_param_ops percent_ops = {
	.set = percent_set,
	.get = param_get_int,
};

module_param_named(enabled, hyos_qos_enabled, bool, 0644);
module_param_cb(task_boost, &percent_ops, &hyos_qos_task_boost, 0644);
module_param_cb(freq_boost, &percent_ops, &hyos_qos_freq_boost, 0644);
module_param_named(prefer_fast, hyos_qos_prefer_fast, bool, 0644);
module_param_named(preempt, hyos_qos_preempt, bool, 0644);
module_param_named(boosts, boosts.counter, int, 0444);

static struct task_struct *get_thread(pid_t tid)
{
	struct task_struct *p;

	if (tid <= 0)
		return NULL;
	rcu_read_lock();
	p = find_task_by_vpid(tid);
	if (p)
		get_task_struct(p);
	rcu_read_unlock();
	return p;
}

static int set_qos(const struct xr_fbt_qos *req)
{
	u32 level = req->mask & XR_FBT_LEVEL_MASK;
	struct task_struct *p;
	int ret = 0;

	if (level > XR_FBT_LEVEL_MAX)
		return -EINVAL;
	p = get_thread(req->tid);
	if (!p)
		return -ESRCH;
	/*
	 * Threads that mark themselves (libhwui, libgui) do it once and never release the level; they
	 * would keep the big cores busy for good. The requests for other processes come from
	 * SchedBoostService, with a timeout each. The exception is the composition level: SurfaceFlinger
	 * sets it on its own threads, and every app waits for them to give a buffer back. Both need the
	 * same right as sched_setscheduler().
	 */
	if (same_thread_group(p, current) && level != HYOS_QOS_COMP_LEVEL)
		goto out;
	if (!capable(CAP_SYS_NICE)) {
		ret = -EPERM;
		goto out;
	}
	WRITE_ONCE(p->hyos_qos, level);
	if (level >= HYOS_QOS_BOOST_LEVEL)
		atomic_inc(&boosts);
out:
	put_task_struct(p);
	return ret;
}

static long xr_fbt_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	struct xr_fbt_qos req;
	struct task_struct *p;

	switch (cmd) {
	case XR_FBT_SET_QOS:
		if (copy_from_user(&req, (void __user *)arg, sizeof(req)))
			return -EFAULT;
		return set_qos(&req);
	case XR_FBT_GET_QOS:
		if (copy_from_user(&req, (void __user *)arg, sizeof(req)))
			return -EFAULT;
		p = get_thread(req.tid);
		if (!p)
			return -ESRCH;
		req.mask = READ_ONCE(p->hyos_qos);
		put_task_struct(p);
		return copy_to_user((void __user *)arg, &req, sizeof(req)) ? -EFAULT : 0;
	case XR_FBT_ASYNC_BINDER:
		/* Priority inheritance of async binder calls: not implemented, harmless to accept. */
		return 0;
	default:
		return -ENOTTY;
	}
}

static const struct file_operations xr_fbt_fops = {
	.owner = THIS_MODULE,
	.unlocked_ioctl = xr_fbt_ioctl,
	.compat_ioctl = xr_fbt_ioctl,
	.llseek = noop_llseek,
};

static struct miscdevice xr_fbt_dev = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "xr_fbt",
	.fops = &xr_fbt_fops,
	.mode = 0666,
};

static int __init xr_fbt_init(void)
{
	unsigned long lowest = ULONG_MAX;
	int cpu;

	for_each_possible_cpu(cpu)
		lowest = min(lowest, topology_get_cpu_scale(NULL, cpu));
	for_each_possible_cpu(cpu)
		if (topology_get_cpu_scale(NULL, cpu) > lowest)
			cpumask_set_cpu(cpu, &hyos_qos_fast_cpus);
	pr_info("xr_fbt: fast cpus %*pbl\n", cpumask_pr_args(&hyos_qos_fast_cpus));
	return misc_register(&xr_fbt_dev);
}
late_initcall(xr_fbt_init);
