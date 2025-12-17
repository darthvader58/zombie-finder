#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/kthread.h>
#include <linux/semaphore.h>
#include <linux/sched.h>
#include <linux/sched/signal.h>
#include <linux/cred.h>
#include <linux/slab.h>
#include<linux/delay.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Shashwat Raj");
MODULE_DESCRIPTION("CSE 330 Project 3");
MODULE_VERSION("1.0");

static int prod = 1;
static int cons = 1;
static int size = 5;
static int uid = 1000;

module_param(prod, int, 0);
MODULE_PARM_DESC(prod, "Number of Producer Threads");
module_param(cons, int, 0);
MODULE_PARM_DESC(cons, "Number of Consumer Threads");
module_param(size, int, 0);
MODULE_PARM_DESC(size, "Shared Buffer Size");
module_param(uid, int, 0);
MODULE_PARM_DESC(uid, "UID of the test user");

#define MAX_BUFFER 256
#define MAX_THREADS 64
#define EXIT_ZOMBIE 0x00000020

struct task_struct *buffer[MAX_BUFFER];
static int in=0;
static int out=0;

static struct semaphore empty;
static struct semaphore full;

static struct task_struct *prod_thread;
static struct task_struct *cons_threads[MAX_THREADS];

static int producerfn(void *arg){
	while (!kthread_should_stop()){
		struct task_struct *p;
		for_each_process(p){
			if ((p->cred->uid.val == uid) && ( p->exit_state & EXIT_ZOMBIE)){
				if (down_interruptible(&empty))
				       	continue;
				buffer[in] = p;
				in = (in+1) % size;
				printk(KERN_INFO "[Producer-1] has produced a zombie process with pid %d and parent pid %d\n", p->pid, p->parent ? p->parent->pid : -1);
				up(&full);
			}
		}
		schedule();
	}
	return 0;
}

static int consumerfn(void *data){
	int idx = *(int *)data;
	while (!kthread_should_stop()){
		if (down_interruptible(&full))
			continue;
		struct task_struct *p = buffer[out];
		out = (out+1) % size;
		if (p && (p->exit_state & EXIT_ZOMBIE)){
			printk(KERN_INFO "[Consumer-%d] has consumed a zombie process with pid %d and parent pid %d\n", idx, p->pid, p->parent ? p->parent->pid : -1);
		}
		up(&empty);
		schedule();
	}
	return 0;
}

static int __init producer_consumer_init(void){
	int i;
	in=0;
	out=0;
	sema_init(&empty, size);
	sema_init(&full, 0);
	if (size<=0 || size>MAX_BUFFER) 
		return -EINVAL;
	if (prod>0){
		prod_thread = kthread_run(producerfn, NULL, "Producer-1");
	}
	for (i=0; i<cons; i++){
		static int ids[MAX_THREADS];
		ids[i]=i+1;
		cons_threads[i] = kthread_run(consumerfn, &ids[i], "Consumer-%d", ids[i]);
	}
	return 0;
}

static void __exit producer_consumer_exit(void){
	int i;
	 if (prod_thread)
		kthread_stop(prod_thread);

	for (i=0; i<cons; i++)
		if (cons_threads[i])
			kthread_stop(cons_threads[i]);
}
						
	

module_init(producer_consumer_init);
module_exit(producer_consumer_exit);
