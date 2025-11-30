// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/list.h>
#include <linux/ktime.h>
#include <linux/bug.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Мирослав Олійник");
MODULE_DESCRIPTION("hello1 module (Variant 1) - BUG_ON + forced kmalloc failure");
MODULE_VERSION("1.0");

static uint times = 1;
module_param(times, uint, 0644);
MODULE_PARM_DESC(times, "Number of times to print Hello, world!");

struct hello_entry {
	struct list_head list;
	ktime_t start;
	ktime_t end;
	uint index;
};

static LIST_HEAD(hello_list);

#define FORCE_FAIL_INDEX 5

static int __init hello1_init(void)
{
	uint i;
	struct hello_entry *ent;

	pr_info("hello1: init, times=%u\n", times);

	BUG_ON(times > 10);

	if (times == 0 || (times >= 5 && times <= 10))
		pr_warn("hello1: unusual times=%u\n", times);

	for (i = 1; i <= times; i++) {

		if (FORCE_FAIL_INDEX == i) {
			pr_err("hello1: FORCED kmalloc NULL at index %u\n", i);
			ent = NULL;
		} else {
			ent = kmalloc(sizeof(*ent), GFP_KERNEL);
		}

		if (!ent) {
			pr_err("hello1: kmalloc failed at index %u\n", i);
			continue;
		}

		ent->start = ktime_get();
		ent->end = ktime_get();
		ent->index = i;
		list_add_tail(&ent->list, &hello_list);
		pr_info("hello1: added entry %u\n", i);
	}

	return 0;
}

static void __exit hello1_exit(void)
{
	struct hello_entry *ent, *tmp;

	pr_info("hello1: exit\n");

	list_for_each_entry_safe(ent, tmp, &hello_list, list) {
		pr_info("hello1: entry %u duration = %lld ns\n",
			ent->index,
			ktime_to_ns(ent->end - ent->start));
		list_del(&ent->list);
		kfree(ent);
	}
}

module_init(hello1_init);
module_exit(hello1_exit);
