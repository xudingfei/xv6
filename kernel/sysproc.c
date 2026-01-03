#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "date.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"

uint64
sys_exit(void)
{
  int n;
  if(argint(0, &n) < 0)
    return -1;
  exit(n);
  return 0;  // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return fork();
}

uint64
sys_wait(void)
{
  uint64 p;
  if(argaddr(0, &p) < 0)
    return -1;
  return wait(p);
}

uint64
sys_sbrk(void)
{
  int addr;
  int n;

  if(argint(0, &n) < 0)
    return -1;
  addr = myproc()->sz;
  if(growproc(n) < 0)
    return -1;
  return addr;
}

uint64
sys_sleep(void)
{
  int n;
  uint ticks0;

  if(argint(0, &n) < 0)
    return -1;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(myproc()->killed){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  backtrace();
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  if(argint(0, &pid) < 0)
    return -1;
  return kill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

uint64
sys_sigalarm(void)
{
  int ticks;
  uint64 handler;

  if(argint(0, &ticks) < 0 || argaddr(1, &handler) < 0) {
    return -1;
  }

  struct proc *p = myproc();

  acquire(&p->lock);
  p->ticks = ticks;
  p->handler = handler;
  p->ticks_pass = 0;
  p->in_handler = 0;
  release(&p->lock);

  return 0;
}

uint64
sys_sigreturn(void)
{
  struct proc *p = myproc();

  // 1. 检查有效性
  if(p->tf_backup == 0) {
    return -1;  // 没有备份的陷阱帧
  }
  
  if(p->in_handler == 0) {
    return -1;  // 不在处理函数中
  }

  // 2. 恢复陷阱帧（使用结构体赋值更安全）
  *p->trapframe = *p->tf_backup;

  // 3. 重置所有 alarm 相关状态
  p->ticks_pass = 0;     // 必须重置，否则会立即再次触发
  p->in_handler = 0;      // 清除处理中标志
  
  // 重要：不要释放 tf_backup 内存！
  // 重要：不要设置 p->tf_backup = 0！
  // 内存只在 freeproc 中释放

  return 0;
}