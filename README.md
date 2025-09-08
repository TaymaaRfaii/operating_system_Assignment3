# Operating Systems – Assignment 3  
### Memory Management & Multi-process Logging 

This project is part of **Operating Systems Course** (Spring 2025, Ben-Gurion University). 
It extends the xv6 operating system to support **shared memory** between processes and builds a **multi-process logging system** on top of it.

---

## 📌 Tasks

### **Task 1: Memory Sharing**
- Implemented `map_shared_pages()` and `unmap_shared_pages()` in the kernel to enable sharing physical pages across processes.  
- Added system calls:
  - `sys_map_shared_pages()`
  - `sys_unmap_shared_pages()`
- Developed **shmem_test.c** to validate functionality:
  - Child writes `"Hello daddy"`, parent reads it.  
  - Verified correct behavior when unmapping memory and reallocating with `malloc()`.  
  - Tested cleanup when child exits without unmapping.  

### **Task 2: Multi-process Logging**
- Built a logging system using a **shared memory buffer**.  
- Forked multiple children (≥4) and mapped the shared buffer.  
- Implemented atomic header writes with `__sync_val_compare_and_swap`.  
- Each message stored as:  
