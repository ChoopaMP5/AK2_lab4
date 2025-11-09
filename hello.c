/* hello.c (з модифікаціями для лабораторної) */
#include <linux/init.h>
#include <linux/module.h>
#include <linux/printk.h>
#include <linux/moduleparam.h>
#include <linux/slab.h>
#include <linux/list.h>
#include <linux/ktime.h>

MODULE_AUTHOR("Serhii Popovych <serhii.popovych@globallogic.com>");
MODULE_DESCRIPTION("Hello, world kernel module with parameters and timestamp list");
MODULE_LICENSE("Dual BSD/GPL");

/* Параметр модуля: кількість друків (uint), за замовчуванням 1 */
static unsigned int count = 1;
module_param(count, uint, 0444);
MODULE_PARM_DESC(count, "Number of times to print 'Hello, world!' (uint). Default=1");

/* Структура для списку подій */
struct hello_event {
	struct list_head list;
	ktime_t time;
};

/* статична голова списку */
static LIST_HEAD(hello_list);

static int __init hello_init(void)
{
	unsigned int i;

	/* Перевірки параметра */
	if (count > 10) {
		printk(KERN_ERR "hello: parameter 'count' = %u > 10 — відмова завантаження.\n", count);
		return -EINVAL;
	}

	if (count == 0 || (count >= 5 && count <= 10)) {
		printk(KERN_WARNING "hello: parameter 'count' = %u — warning (0 or between 5 and 10).\n", count);
	}

	/* Виділяємо структуру та друкуємо 'Hello, world!' count разів */
	for (i = 0; i < count; ++i) {
		struct hello_event *ev;

		ev = kmalloc(sizeof(*ev), GFP_KERNEL);
		if (!ev) {
			printk(KERN_ERR "hello: kmalloc failed at iteration %u\n", i);
			/* У разі OOM — очищаємо вже додані елементи та повертаємо помилку */
			goto err_cleanup;
		}

		ev->time = ktime_get();
		INIT_LIST_HEAD(&ev->list);
		list_add_tail(&ev->list, &hello_list);

		printk(KERN_EMERG "Hello, world! (iteration %u)\n", i + 1);
	}

	return 0;

err_cleanup:
	/* видалити всі елементи списку */
	{
		struct hello_event *pos, *tmp;
		list_for_each_entry_safe(pos, tmp, &hello_list, list) {
			list_del(&pos->list);
			kfree(pos);
		}
	}
	return -ENOMEM;
}

static void __exit hello_exit(void)
{
	struct hello_event *pos, *tmp;

	/* Пройти по списку, надрукувати час в наносекундах, видалити і звільнити */
	list_for_each_entry_safe(pos, tmp, &hello_list, list) {
		long long ns = (long long)ktime_to_ns(pos->time);
		printk(KERN_INFO "hello: event time = %lld ns\n", ns);
		list_del(&pos->list);
		kfree(pos);
	}

	printk(KERN_INFO "hello: module unloaded\n");
}

module_init(hello_init);
module_exit(hello_exit);

