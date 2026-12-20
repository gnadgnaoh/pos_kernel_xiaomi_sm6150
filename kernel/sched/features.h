/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Only run entities that are owed service (lag >= 0), the first E in EEVDF.
 * With this off the pick is plain earliest virtual deadline first. Lag is
 * still preserved across sleep (PLACE_LAG), so long term service keeps
 * following the weights, but a task that got slightly ahead of the average
 * is not held back until the others catch up. That keeps wakeup tails short:
 * in an 8 CPU qemu run the worst wakeup delay next to CPU hogs stayed around
 * 4 ms with this off and went up to 6-8 ms with it on. Same default as the
 * ChromeOS and Spiteful EEVDF kernels.
 */
#define SCHED_FEAT_ENFORCE_ELIGIBILITY 0

/*
 * Using the avg_vruntime, do the right thing and preserve lag across
 * sleep+wake cycles. EEVDF placement strategy #1, #2 if disabled.
 *
 * Keep this on. With it off every wakeup forgives the lag a task built up,
 * so threads that sleep a lot (pipe or binder style ping-pong) are put back
 * at the 0-lag point each time: at nice 0 they lose to a CPU hog on the same
 * CPU (about 14x fewer round trips than CFS in qemu), at nice -10 they
 * starve it.
 */
#define SCHED_FEAT_PLACE_LAG 1

/*
 * Let negative lag wear off while the task sleeps, at the rate the 0-lag
 * point would have moved past it, and never let it turn into positive lag.
 * Mainline gets the same effect from DELAY_DEQUEUE + DELAY_ZERO: a task
 * that goes to sleep while not eligible stays queued until the average
 * catches up with it, and its lag is clipped to 0 when it finally leaves.
 *
 * Without this a thread that wakes often and runs a little each time, like
 * an Android UI thread or RenderThread at nice -10, keeps the debt of every
 * burst and drifts to the negative lag limit. Its wakeup deadline then lands
 * behind that of the running CPU hog and it waits for the hog's slice to
 * run out. In an 8 CPU qemu, nice -10 doing 300us of work every 4ms next to
 * 4 hogs waited 350-400us on average for its wakeup without this and
 * 190-260us with it, about the same as on CFS.
 *
 * With DELAY_DEQUEUE on as well, this still covers what that leaves out:
 * group entities, tasks that sleep in a special state, and delayed tasks
 * that have to leave before their lag is paid off (class change, CPU going
 * down, wait_task_inactive()).
 */
#define SCHED_FEAT_PLACE_LAG_DECAY 1

/*
 * Give new tasks half a slice to ease into the competition.
 */
#define SCHED_FEAT_PLACE_DEADLINE_INITIAL 1

/*
 * Preserve relative virtual deadline on 'migration'.
 */
#define SCHED_FEAT_PLACE_REL_DEADLINE 1

/*
 * Inhibit (wakeup) preemption until the current task has either matched the
 * 0-lag point or until is has exhausted it's slice.
 *
 * Off: it trades wakeup latency for throughput, which is the wrong way round
 * for a phone.
 */
#define SCHED_FEAT_RUN_TO_PARITY 0

/*
 * Delay the dequeue of a task that goes to sleep while it is not eligible,
 * that is after it got more than its share. It stays queued and keeps
 * competing, so its negative lag wears off at the rate the 0-lag point
 * really moves. If it wakes up before that, it is just put back in line,
 * without a dequeue, placement and enqueue. Once it is eligible again it
 * can come out of the pick; then it is dequeued for good and the pick goes
 * on.
 *
 * Only tasks are delayed, never group entities, and never tasks that sleep
 * in a special state (stopped, traced, parked, dead). Eligibility is checked
 * for real for delayed tasks, also with ENFORCE_ELIGIBILITY off: the EDF pick
 * passes over a delayed task until it is eligible. Without that the task
 * that just went to sleep would mostly still have the earliest deadline and
 * be dequeued in the same pick, debt and all.
 *
 * While a task is delayed its lag can only shrink: tasks that join the
 * queue can move the average back, but its debt never gets bigger than
 * when it went to sleep. DELAY_ZERO also clips positive lag to 0 when it
 * wakes up or leaves, so it gains nothing from waiting past the 0-lag point.
 */
#define SCHED_FEAT_DELAY_DEQUEUE 1
#define SCHED_FEAT_DELAY_ZERO 1

/*
 * Wake a delayed task up through select_task_rq(), like a task that is not
 * queued, instead of putting it back in line on the CPU it slept on. The
 * wakeup is where EAS places a task: a delayed task that is only requeued
 * stays where it is, on a busy or a little CPU, whatever its wakeup would
 * have chosen. Tasks that cannot move, and tasks whose CPU runs their wakeup
 * buddy, are still requeued in place.
 *
 * This is Mike Galbraith's v2 fix for the fio regression that delayed
 * dequeue brought upstream, where wakees had lost the ability to migrate.
 * It was not merged: on that server fio random writes got their speed back
 * and random reads lost 10-15%. On a big.LITTLE phone the wakeup is what
 * places a task on a little or a big CPU, so here it is on.
 */
#define SCHED_FEAT_DELAY_WAKE_SELECT 1

/*
 * Prefer to schedule the task we woke last (assuming it failed
 * wakeup-preemption), since its likely going to consume data we
 * touched, increases cache locality.
 *
 * Only honoured while the buddy is eligible, so it must stay off as long as
 * ENFORCE_ELIGIBILITY is off: the buddy would otherwise always be picked.
 */
#define SCHED_FEAT_NEXT_BUDDY 0

/*
 * Consider buddies to be cache hot, decreases the likelyness of a
 * cache buddy being migrated away, increases cache locality.
 */
#define SCHED_FEAT_CACHE_HOT_BUDDY 1

/*
 * Allow wakeup-time preemption of the current task:
 */
#define SCHED_FEAT_WAKEUP_PREEMPTION 1

#define SCHED_FEAT_HRTICK 0
#define SCHED_FEAT_DOUBLE_TICK 0
#define SCHED_FEAT_LB_BIAS 0

/*
 * Decrement CPU capacity based on time not spent running tasks
 */
#define SCHED_FEAT_NONTASK_CAPACITY 0

/*
 * Queue remote wakeups on the target CPU and process them
 * using the scheduler IPI. Reduces rq->lock contention/bounces.
 */
#define SCHED_FEAT_TTWU_QUEUE 1

/*
 * When doing wakeups, attempt to limit superfluous scans of the LLC domain.
 */
#define SCHED_FEAT_SIS_AVG_CPU 0
#define SCHED_FEAT_SIS_PROP 1

/*
 * Issue a WARN when we do multiple update_rq_clock() calls
 * in a single rq->lock section. Default disabled because the
 * annotations are not complete.
 */
#define SCHED_FEAT_WARN_DOUBLE_CLOCK 0

#if defined(CONFIG_IRQ_WORK) && defined(CONFIG_SMP)
/*
 * In order to avoid a thundering herd attack of CPUs that are
 * lowering their priorities at the same time, and there being
 * a single CPU that has an RT task that can migrate and is waiting
 * to run, where the other CPUs will try to take that CPUs
 * rq lock and possibly create a large contention, sending an
 * IPI to that CPU and let that CPU push the RT task to where
 * it should go may be a better scenario.
 */
#define SCHED_FEAT_RT_PUSH_IPI 1
#else
#define SCHED_FEAT_RT_PUSH_IPI 0
#endif

#define SCHED_FEAT_RT_RUNTIME_SHARE 1
#define SCHED_FEAT_LB_MIN 0
#define SCHED_FEAT_ATTACH_AGE_LOAD 1

#define SCHED_FEAT_WA_IDLE 1
#define SCHED_FEAT_WA_WEIGHT 1
#define SCHED_FEAT_WA_BIAS 1

/*
 * UtilEstimation. Use estimated CPU utilization.
 */
#define SCHED_FEAT_UTIL_EST 1
#define SCHED_FEAT_UTIL_EST_FASTUP 1

/*
 * Energy aware scheduling. Use platform energy model to guide scheduling
 * decisions optimizing for energy efficiency.
 */
#ifdef CONFIG_DEFAULT_USE_ENERGY_AWARE
#define SCHED_FEAT_ENERGY_AWARE 1
#else
#define SCHED_FEAT_ENERGY_AWARE 0
#endif

/*
 * Energy aware scheduling algorithm choices:
 * EAS_PREFER_IDLE
 *   Direct tasks in a schedtune.prefer_idle=1 group through
 *   the EAS path for wakeup task placement. Otherwise, put
 *   those tasks through the mainline slow path.
 * FIND_BEST_TARGET
 *   Limit the number of placement options for which we calculate
 *   energy by using heuristics to select 'best idle' and
 *   'best active' cpu options.
 * FBT_STRICT_ORDER
 *   ON: If the target CPU saves any energy, use that.
 *   OFF: Use whichever of target or backup saves most.
 */
#define SCHED_FEAT_EAS_PREFER_IDLE 0
#define SCHED_FEAT_FIND_BEST_TARGET 1
#define SCHED_FEAT_FBT_STRICT_ORDER 0

/*
 * Apply schedtune boost hold to tasks of all sched classes.
 * If enabled, schedtune will hold the boost applied to a CPU
 * for 50ms regardless of task activation - if the task is
 * still running 50ms later, the boost hold expires and schedtune
 * boost will expire immediately the task stops.
 * If disabled, this behaviour will only apply to tasks of the
 * RT class.
 */
#define SCHED_FEAT_SCHEDTUNE_BOOST_HOLD_ALL 0
