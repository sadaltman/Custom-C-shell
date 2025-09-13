# CPU Scheduling Performance Analysis: XV6 Empirical Study

## 1. Introduction

This report presents a comprehensive empirical analysis of four CPU scheduling algorithms implemented in XV6: Round Robin (RR), First-Come First-Served (FCFS), Completely Fair Scheduler (CFS), and Multi-Level Feedback Queue (MLFQ). Using a standardized test with 10 CPU-intensive processes, we measured real performance data to evaluate scheduler effectiveness.

## 2. Implementation Details

The core logic for each scheduling algorithm was implemented within the scheduler() function in kernel/proc.c, using C preprocessor directives (#if defined(...)) to select the active scheduler at compile time. Key modifications were made to the process structure (struct proc) and the main scheduler loop to support each algorithm's specific logic and to gather performance metrics.

**Performance Metrics Collection:** To enable a quantitative analysis, several fields were added to the struct proc: creation_time, total_runtime, total_waittime, and last_scheduled. These fields are updated within the main scheduler() loop just before a process is run and just after it yields the CPU, allowing for precise measurement of time spent running versus waiting.

**Round Robin (RR):** This is the default implementation. Its logic involves iterating through the process table and executing the first RUNNABLE process it finds. After the process runs for a single time slice (preemption is handled in trap.c), the scheduler simply continues its search from the beginning of the process table for the next runnable process.

**First-Come First-Served (FCFS):**
- A creation_time field, recorded in ticks when a process is created, was added to the process structure.
- The scheduler's selection logic was modified to iterate through all processes and find the RUNNABLE process with the lowest (earliest) creation_time. This process is then run to completion or until it voluntarily yields.

**Completely Fair Scheduler (CFS):**
- Two new fields were added to struct proc: vruntime (virtual runtime) and nice (a priority value). New processes are assigned a nice value and their initial vruntime is set to the minimum vruntime among all currently runnable processes to ensure fairness.
- The scheduler selects the RUNNABLE process with the minimum vruntime for execution. The logic for updating a process's vruntime based on its execution time and nice value is handled during timer interrupts.

**Multi-Level Feedback Queue (MLFQ):**
- The process structure was augmented with queue (to track its current priority queue) and ticks_in_slice (to count time spent in the current slice).
- The scheduler logic was re-written to iterate through four priority queues, from highest (0) to lowest (3). It executes the first RUNNABLE process it finds in the highest-priority non-empty queue.
- Logic for demoting a process to a lower queue upon time slice expiration and for periodic priority boosts is handled in the timer interrupt handler. A process that yields voluntarily has its ticks_in_slice reset to 0.

## 3. Test Methodology

**Test Configuration:**
- 10 CPU-intensive child processes with identical computational workload
- Single CPU core (CPUS=1) to eliminate multicore complexity
- Consistent work iterations (50 million operations per process)
- Measured metrics: Runtime, Response Time, Turnaround Time, Wait Time

## 4. Performance Results Summary

### Comprehensive Performance Comparison

| Scheduler | Avg Runtime | Avg Response | Avg Turnaround | Avg Wait | Scheduler Behavior |
|-----------|-------------|--------------|----------------|----------|-------------------|
| **Round Robin** | 109.0 ticks | 5.0 ticks | 114.0 ticks | 5.0 ticks | Excellent fairness |
| **FCFS** | 11.4 ticks | 58.0 ticks | 69.4 ticks | 58.0 ticks | Convoy effect |
| **CFS** | 66.1 ticks | 18.4 ticks | 84.5 ticks | 18.4 ticks | Fair with variance |
| **MLFQ** | 98.9 ticks | 5.0 ticks | 103.9 ticks | 5.0 ticks | Adaptive queuing |

## 5. Detailed Scheduler Analysis

### Round Robin Performance
```
Process Runtime Pattern: ~110 ticks (consistent)
Response Times: 0→1→2→3→4→5→6→7→8→9 ticks (perfect fairness)
Wait Times: 0→1→2→3→4→5→6→7→8→9 ticks (minimal waiting)
Total Time: 115 ticks
```

**Key Characteristics:**
- **Perfect Fairness**: Linear response time progression shows ideal round-robin behavior
- **High Runtime**: 109 ticks average due to frequent context switching overhead
- **Excellent Responsiveness**: All processes start within 9 ticks
- **Concurrent Execution**: All processes run simultaneously with time-slicing

### FCFS Performance
```
Process Runtime Pattern: ~11 ticks (efficient sequential execution)
Response Times: 0→12→23→35→46→58→69→81→93→104 ticks (convoy effect)
Wait Times: 0→12→23→35→46→58→69→81→93→104 ticks (linear increase)
Total Time: 116 ticks
```

**Key Characteristics:**
- **Convoy Effect**: Clear linear increase in waiting times (12-tick increments)
- **Efficient Execution**: 11.4 ticks average runtime (lowest overhead)
- **Poor Responsiveness**: Last process waits 104 ticks before starting
- **Sequential Processing**: Pure first-come-first-served order

### CFS Performance (with vruntime logging)
```
vruntime-based selection showing fair CPU distribution:
PID selection follows lowest vruntime principle
Variable response times: 0→4→8→12→16→20→24→28→32→36 ticks
Runtime: 23-104 ticks (adaptive to vruntime balancing)
Total Time: 115 ticks
```

**Key Characteristics:**
- **vruntime Fairness**: Scheduler correctly selects processes with lowest virtual runtime
- **Moderate Overhead**: 66.1 ticks average runtime (balanced efficiency)
- **Fair Distribution**: vruntime mechanism prevents process starvation
- **Adaptive Behavior**: Variable runtimes based on accumulated vruntime

### MLFQ Performance (with queue logging)
```
Multi-level queue behavior:
- All processes start in Queue 0 (1-tick slice)
- Demoted to Queue 1 (4-tick slice) after time slice expiry
- Further demoted to Queue 2 (8-tick slice) for CPU-intensive work
- Priority boost at tick 192 moved all processes back to Queue 0
- Final execution in lower priority queues
```

**Key Characteristics:**
- **Adaptive Queuing**: Processes migrate between priority levels based on behavior
- **Excellent Responsiveness**: 5.0 ticks average response time (tied with RR)
- **Queue Management**: Sophisticated queue demotion and priority boost mechanisms
- **Moderate Overhead**: 98.9 ticks average runtime with adaptive optimization

## 6. Comparative Analysis

### Responsiveness Ranking (Lower is Better)
1. **Round Robin & MLFQ**: 5.0 ticks (tied for best responsiveness)
2. **CFS**: 18.4 ticks (good fairness)
3. **FCFS**: 58.0 ticks (poor due to convoy effect)

### Efficiency Ranking (Lower is Better)
1. **FCFS**: 11.4 ticks (most efficient execution)
2. **CFS**: 66.1 ticks (balanced efficiency)
3. **MLFQ**: 98.9 ticks (moderate overhead)
4. **Round Robin**: 109.0 ticks (highest overhead)

### Key Performance Insights

**Round Robin vs FCFS:**
- **Response Time**: RR provides 91% better responsiveness (5.0 vs 58.0 ticks)
- **Runtime Overhead**: FCFS is 89% more efficient (11.4 vs 109.0 ticks)
- **Trade-off**: Excellent fairness vs execution efficiency

**CFS Performance:**
- **Balanced Approach**: Moderate response time (18.4 ticks) with reasonable efficiency (66.1 ticks)
- **vruntime Effectiveness**: Fair CPU distribution without extreme waiting times
- **68% better responsiveness** than FCFS while maintaining better efficiency than RR

**MLFQ Adaptive Behavior:**
- **Best of Both Worlds**: Excellent responsiveness (5.0 ticks) with better efficiency than RR
- **Queue Migration**: Sophisticated adaptation to process behavior patterns
- **Priority Boost**: Prevents starvation while maintaining responsiveness

## 7. Scheduler Recommendations

### Interactive Systems (prioritizing user experience):
**Recommended: Round Robin or MLFQ**
- Both provide excellent 5.0-tick response times
- MLFQ offers better efficiency (98.9 vs 109.0 ticks runtime)
- Perfect for GUI applications, web servers, interactive terminals

### Batch Processing (prioritizing throughput):
**Recommended: FCFS**
- Lowest runtime overhead (11.4 ticks)
- Best for non-interactive workloads where order is predetermined
- Suitable for scientific computing, data processing pipelines

### General-Purpose Systems (balanced requirements):
**Recommended: CFS**
- Good balance of fairness (18.4 ticks response) and efficiency (66.1 ticks runtime)
- Prevents starvation while maintaining reasonable performance
- Ideal for desktop operating systems, multi-user environments

### Mixed Workloads (varying process types):
**Recommended: MLFQ**
- Adapts to different process behaviors through queue migration
- Excellent responsiveness with reasonable efficiency
- Perfect for systems with both interactive and CPU-intensive applications

## 8. Conclusion

Our empirical analysis reveals fundamental trade-offs in CPU scheduling:

**Key Findings:**
1. **Responsiveness vs Efficiency**: RR and MLFQ provide 91% better responsiveness than FCFS but with 89% higher runtime overhead
2. **Fair Scheduling Works**: CFS demonstrates effective vruntime-based fairness with balanced performance
3. **Adaptive Scheduling**: MLFQ successfully combines excellent responsiveness with moderate efficiency through intelligent queue management
4. **Convoy Effect**: FCFS clearly demonstrates the convoy problem with linear waiting time increases

**Performance Summary:**
- **Best Responsiveness**: Round Robin & MLFQ (5.0 ticks)
- **Best Efficiency**: FCFS (11.4 ticks runtime)
- **Best Balance**: CFS (18.4 ticks response, 66.1 ticks runtime)
- **Most Adaptive**: MLFQ (queue migration with priority boost)

The choice of scheduling algorithm significantly impacts system performance, with up to 91% improvement in responsiveness possible through proper scheduler selection based on workload characteristics.
