/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _LINUX_LRU_GEN_EXT_H
#define _LINUX_LRU_GEN_EXT_H

/*
 * Private zero-ABI-drift extension header for Multi-Gen LRU (MGLRU) on
 * Linux 5.4 QGKI. NEVER include this header from public ABI headers
 * (mm_types.h, mmzone.h, memcontrol.h, sched.h, swap.h, cgroup.h, nodemask.h).
 */

/* Must be visible when generating include/generated/bounds.h */
#define MIN_NR_GENS		2U
#define MAX_NR_GENS		4U
#define MAX_NR_TIERS		4U

#ifndef __GENERATING_BOUNDS_H

#include <linux/types.h>
#include <linux/list.h>
#include <linux/spinlock.h>
#include <linux/atomic.h>
#include <linux/mutex.h>
#include <linux/nodemask.h>
#include <linux/mmzone.h>
#include <linux/memcontrol.h>
#include <linux/cgroup.h>
#include <linux/mm_types.h>

/* Unused bit in task_struct->atomic_flags (only bits 0..7 are used on 5.4) */
#define PFA_IN_LRU_FAULT	16

#ifdef CONFIG_LRU_GEN

enum {
	LRU_GEN_ANON,
	LRU_GEN_FILE,
};

enum {
	LRU_GEN_CORE,
	LRU_GEN_MM_WALK,
	LRU_GEN_NONLEAF_YOUNG,
	NR_LRU_GEN_CAPS
};

#define MIN_LRU_BATCH		BITS_PER_LONG
#define MAX_LRU_BATCH		(MIN_LRU_BATCH * 64)

#ifdef CONFIG_LRU_GEN_STATS
#define NR_HIST_GENS		MAX_NR_GENS
#else
#define NR_HIST_GENS		1U
#endif

struct lru_gen_struct {
	/* the aging increments the youngest generation number */
	unsigned long max_seq;
	/* the eviction increments the oldest generation numbers */
	unsigned long min_seq[ANON_AND_FILE];
	/* the birth time of each generation in jiffies */
	unsigned long timestamps[MAX_NR_GENS];
	/* the multi-gen LRU lists, lazily sorted on eviction */
	struct list_head lists[MAX_NR_GENS][ANON_AND_FILE][MAX_NR_ZONES];
	/* the multi-gen LRU sizes, eventually consistent */
	long nr_pages[MAX_NR_GENS][ANON_AND_FILE][MAX_NR_ZONES];
	/* the exponential moving average of refaulted */
	unsigned long avg_refaulted[ANON_AND_FILE][MAX_NR_TIERS];
	/* the exponential moving average of evicted+protected */
	unsigned long avg_total[ANON_AND_FILE][MAX_NR_TIERS];
	/* the first tier doesn't need protection, hence the minus one */
	unsigned long protected[NR_HIST_GENS][ANON_AND_FILE][MAX_NR_TIERS - 1];
	/* can be modified without holding the LRU lock */
	atomic_long_t evicted[NR_HIST_GENS][ANON_AND_FILE][MAX_NR_TIERS];
	atomic_long_t refaulted[NR_HIST_GENS][ANON_AND_FILE][MAX_NR_TIERS];
	/* whether the multi-gen LRU is enabled */
	bool enabled;
};

enum {
	MM_LEAF_TOTAL,		/* total leaf entries */
	MM_LEAF_OLD,		/* old leaf entries */
	MM_LEAF_YOUNG,		/* young leaf entries */
	MM_NONLEAF_TOTAL,	/* total non-leaf entries */
	MM_NONLEAF_FOUND,	/* non-leaf entries found in Bloom filters */
	MM_NONLEAF_ADDED,	/* non-leaf entries added to Bloom filters */
	NR_MM_STATS
};

/* double-buffering Bloom filters */
#define NR_BLOOM_FILTERS	2

struct lru_gen_mm_state {
	/* set to max_seq after each iteration */
	unsigned long seq;
	/* where the current iteration continues after */
	struct list_head *head;
	/* where the last iteration ended before */
	struct list_head *tail;
	/* Bloom filters flip after each iteration */
	unsigned long *filters[NR_BLOOM_FILTERS];
	/* the mm stats for debugging */
	unsigned long stats[NR_HIST_GENS][NR_MM_STATS];
};

struct lru_gen_mm_walk {
	/* the lruvec under reclaim */
	struct lruvec *lruvec;
	/* unstable max_seq from lru_gen_struct */
	unsigned long max_seq;
	/* the next address within an mm to scan */
	unsigned long next_addr;
	/* to batch promoted pages */
	int nr_pages[MAX_NR_GENS][ANON_AND_FILE][MAX_NR_ZONES];
	/* to batch the mm stats */
	int mm_stats[NR_MM_STATS];
	/* total batched items */
	int batched;
	bool can_swap;
	bool full_scan;
};

struct lru_gen_mm_list {
	/* mm_struct list for page table walkers */
	struct list_head fifo;
	/* protects the list above */
	spinlock_t lock;
};

/* Private slab tail appended after mm_struct + mm_cpumask in mm_cachep */
struct lru_gen_mm_ext {
	struct list_head list;
	struct mm_struct *mm;
	nodemask_t nodes;
#ifdef CONFIG_MEMCG
	struct mem_cgroup *memcg;
#endif
};

/* Private wrapper around struct mem_cgroup_per_node (pn MUST be offset 0) */
struct mem_cgroup_per_node_ext {
	struct mem_cgroup_per_node pn;
	struct lru_gen_struct lrugen;
	struct lru_gen_mm_state mm_state;
};

extern unsigned int lru_gen_mm_ext_offset;
extern struct lru_gen_mm_walk lru_gen_pgdat_walk[MAX_NUMNODES];
extern struct lru_gen_struct lru_gen_pgdat_lrugen[MAX_NUMNODES];
extern struct lru_gen_mm_state lru_gen_pgdat_mm_state[MAX_NUMNODES];

#if MAX_NUMNODES == 1
#ifndef next_memory_node
#define next_memory_node(nid)	(MAX_NUMNODES)
#endif
#endif

#ifdef CONFIG_CGROUPS
extern struct mutex cgroup_mutex;

static inline void cgroup_lock(void)
{
	mutex_lock(&cgroup_mutex);
}

static inline void cgroup_unlock(void)
{
	mutex_unlock(&cgroup_mutex);
}
#else
static inline void cgroup_lock(void) {}
static inline void cgroup_unlock(void) {}
#endif

#ifdef CONFIG_MEMCG
static inline bool mem_cgroup_trylock_pages(struct mem_cgroup *memcg)
{
	rcu_read_lock();

	if (mem_cgroup_disabled() || !atomic_read(&memcg->moving_account))
		return true;

	rcu_read_unlock();
	return false;
}

static inline void mem_cgroup_unlock_pages(void)
{
	rcu_read_unlock();
}
#else
static inline bool mem_cgroup_trylock_pages(struct mem_cgroup *memcg)
{
	rcu_read_lock();
	return true;
}

static inline void mem_cgroup_unlock_pages(void)
{
	rcu_read_unlock();
}
#endif

static inline struct lru_gen_struct *lru_gen_from_lruvec(struct lruvec *lruvec)
{
#ifdef CONFIG_MEMCG
	int nid;
	struct mem_cgroup_per_node *pn;
	struct mem_cgroup_per_node_ext *ext;

	if (unlikely(mem_cgroup_disabled())) {
		nid = lruvec_pgdat(lruvec)->node_id;
		return &lru_gen_pgdat_lrugen[nid];
	}
	/* Early boot: free_area_init_core() initializes pgdat->lruvec */
	if (unlikely(lruvec == &NODE_DATA(0)->lruvec))
		return &lru_gen_pgdat_lrugen[0];
#if MAX_NUMNODES > 1
	for_each_node(nid) {
		if (unlikely(lruvec == &NODE_DATA(nid)->lruvec))
			return &lru_gen_pgdat_lrugen[nid];
	}
#endif
	pn = container_of(lruvec, struct mem_cgroup_per_node, lruvec);
	ext = container_of(pn, struct mem_cgroup_per_node_ext, pn);
	return &ext->lrugen;
#else
	return &lru_gen_pgdat_lrugen[lruvec_pgdat(lruvec)->node_id];
#endif
}

static inline struct lru_gen_mm_state *
lru_gen_mm_state_from_lruvec(struct lruvec *lruvec)
{
#ifdef CONFIG_MEMCG
	int nid;
	struct mem_cgroup_per_node *pn;
	struct mem_cgroup_per_node_ext *ext;

	if (unlikely(mem_cgroup_disabled())) {
		nid = lruvec_pgdat(lruvec)->node_id;
		return &lru_gen_pgdat_mm_state[nid];
	}
	if (unlikely(lruvec == &NODE_DATA(0)->lruvec))
		return &lru_gen_pgdat_mm_state[0];
#if MAX_NUMNODES > 1
	for_each_node(nid) {
		if (unlikely(lruvec == &NODE_DATA(nid)->lruvec))
			return &lru_gen_pgdat_mm_state[nid];
	}
#endif
	pn = container_of(lruvec, struct mem_cgroup_per_node, lruvec);
	ext = container_of(pn, struct mem_cgroup_per_node_ext, pn);
	return &ext->mm_state;
#else
	return &lru_gen_pgdat_mm_state[lruvec_pgdat(lruvec)->node_id];
#endif
}

static inline struct lru_gen_mm_ext *mm_lru_gen_ext(struct mm_struct *mm)
{
	if (unlikely(!mm || mm == &init_mm || !lru_gen_mm_ext_offset))
		return NULL;
	return (struct lru_gen_mm_ext *)((char *)mm + lru_gen_mm_ext_offset);
}

static inline unsigned int lru_gen_memcg_ext_offset(void)
{
	unsigned int size = sizeof(struct mem_cgroup);

	size += nr_node_ids * sizeof(struct mem_cgroup_per_node *);
	return ALIGN(size, __alignof__(struct lru_gen_mm_list));
}

static inline struct lru_gen_mm_list *
lru_gen_mm_list_from_memcg(struct mem_cgroup *memcg)
{
	return (struct lru_gen_mm_list *)((char *)memcg +
					  lru_gen_memcg_ext_offset());
}

struct page_vma_mapped_walk;

void *lru_gen_eviction(struct page *page);
void lru_gen_refault(struct page *page, void *shadow);
void lru_gen_init_lruvec(struct lruvec *lruvec);
void lru_gen_look_around(struct page_vma_mapped_walk *pvmw);

#ifdef CONFIG_MEMCG
void lru_gen_init_memcg(struct mem_cgroup *memcg);
void lru_gen_exit_memcg(struct mem_cgroup *memcg);
void lru_gen_migrate_mm(struct mm_struct *mm);
#else
static inline void lru_gen_init_memcg(struct mem_cgroup *memcg) {}
static inline void lru_gen_exit_memcg(struct mem_cgroup *memcg) {}
static inline void lru_gen_migrate_mm(struct mm_struct *mm) {}
#endif

void lru_gen_add_mm(struct mm_struct *mm);
void lru_gen_del_mm(struct mm_struct *mm);

static inline void lru_gen_init_mm(struct mm_struct *mm)
{
	struct lru_gen_mm_ext *ext = mm_lru_gen_ext(mm);

	if (unlikely(!ext))
		return;

	INIT_LIST_HEAD(&ext->list);
	ext->mm = mm;
	nodes_clear(ext->nodes);
#ifdef CONFIG_MEMCG
	ext->memcg = NULL;
#endif
}

static inline void lru_gen_use_mm(struct mm_struct *mm)
{
	struct lru_gen_mm_ext *ext = mm_lru_gen_ext(mm);

	if (likely(ext))
		nodes_setall(ext->nodes);
}

#else /* !CONFIG_LRU_GEN */

struct page_vma_mapped_walk;

static inline void *lru_gen_eviction(struct page *page) { return NULL; }
static inline void lru_gen_refault(struct page *page, void *shadow) {}
static inline void lru_gen_init_lruvec(struct lruvec *lruvec) {}
static inline void lru_gen_look_around(struct page_vma_mapped_walk *pvmw) {}
static inline void lru_gen_init_memcg(struct mem_cgroup *memcg) {}
static inline void lru_gen_exit_memcg(struct mem_cgroup *memcg) {}
static inline void lru_gen_add_mm(struct mm_struct *mm) {}
static inline void lru_gen_del_mm(struct mm_struct *mm) {}
static inline void lru_gen_migrate_mm(struct mm_struct *mm) {}
static inline void lru_gen_init_mm(struct mm_struct *mm) {}
static inline void lru_gen_use_mm(struct mm_struct *mm) {}

#endif /* CONFIG_LRU_GEN */
#endif /* __GENERATING_BOUNDS_H */
#endif /* _LINUX_LRU_GEN_EXT_H */
