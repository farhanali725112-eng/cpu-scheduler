#include <iostream>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <climits>
#include <string>

using namespace std;

// ---------------------------------------------
//  DATA STRUCTURES
// ---------------------------------------------

struct Process {
    int pid;          // Process ID
    int at;           // Arrival Time
    int bt;           // Burst Time
    int priority;     // Priority (lower number = higher priority)
    int ct;           // Completion Time
    int tat;          // Turnaround Time  (CT - AT)
    int wt;           // Waiting Time     (TAT - BT)
    int remaining;    // Remaining burst (used by RR)
};

// A Gantt block stores what ran and for how long
struct GanttBlock {
    string label;     // "P1", "P2", "IDLE", etc.
    int start;
    int end;
};

// ---------------------------------------------
//  DISPLAY HELPERS
// ---------------------------------------------

void printLine(char ch = '-', int len = 70) {
    cout << string(len, ch) << "\n";
}

void printHeader(const string& title) {
    printLine('=');
    cout << "  " << title << "\n";
    printLine('=');
}

/* Print a compact text-based Gantt chart */
void printGantt(const vector<GanttBlock>& gantt) {
    cout << "\n  GANTT CHART\n";
    printLine('-', 70);

    // Top bar  +-----------+
    cout << "  |";
    for (const auto& b : gantt) {
        int width = max(5, (b.end - b.start) * 2 + 1);
        string label = b.label;
        // Center the label
        int pad  = width - (int)label.size();
        int lpad = pad / 2;
        int rpad = pad - lpad;
        cout << string(lpad, ' ') << label << string(rpad, ' ') << "|";
    }
    cout << "\n";

    // Bottom timeline
    cout << "  ";
    cout << gantt.front().start;
    for (const auto& b : gantt) {
        int width = max(5, (b.end - b.start) * 2 + 1);
        // right-align the end-time
        cout << string(width - 1, ' ') << b.end;
    }
    cout << "\n";
    printLine('-', 70);
}

/* Print the per-process result table */
void printTable(const vector<Process>& procs) {
    cout << "\n";
    printLine('-', 60);
    cout << "  " << left
         << setw(6)  << "PID"
         << setw(8)  << "AT"
         << setw(8)  << "BT"
         << setw(8)  << "CT"
         << setw(8)  << "TAT"
         << setw(8)  << "WT"
         << "\n";
    printLine('-', 60);

    double sumTAT = 0, sumWT = 0;
    for (const auto& p : procs) {
        cout << "  " << left
             << setw(6) << ("P" + to_string(p.pid))
             << setw(8) << p.at
             << setw(8) << p.bt
             << setw(8) << p.ct
             << setw(8) << p.tat
             << setw(8) << p.wt
             << "\n";
        sumTAT += p.tat;
        sumWT  += p.wt;
    }

    printLine('-', 60);
    int n = (int)procs.size();
    cout << fixed << setprecision(2);
    cout << "\n  Average Turnaround Time : " << sumTAT / n
         << "\n  Average Waiting Time    : " << sumWT  / n << "\n\n";
}

/* Return average waiting time (used for comparison) */
double avgWT(const vector<Process>& procs) {
    double s = 0;
    for (const auto& p : procs) s += p.wt;
    return s / procs.size();
}

// ---------------------------------------------
//  INPUT HELPER
// ---------------------------------------------

/* Read process data from the user */
vector<Process> readProcesses(bool needPriority = false) {
    int n;
    cout << "\n  Enter number of processes: ";
    cin >> n;

    vector<Process> procs(n);
    for (int i = 0; i < n; i++) {
        cout << "\n  -- Process " << (i + 1) << " --\n";
        cout << "    Process ID   : ";
        cin >> procs[i].pid;
        cout << "    Arrival Time : ";
        cin >> procs[i].at;
        cout << "    Burst Time   : ";
        cin >> procs[i].bt;
        if (needPriority) {
            cout << "    Priority (lower = higher priority): ";
            cin >> procs[i].priority;
        } else {
            procs[i].priority = 0;
        }
        procs[i].remaining = procs[i].bt;
        procs[i].ct = procs[i].tat = procs[i].wt = 0;
    }
    return procs;
}

// ---------------------------------------------
//  ALGORITHM 1 — FIRST COME FIRST SERVE
// ---------------------------------------------

/*
 * FCFS: Sort by arrival time; break ties by PID.
 * Non-preemptive. Idle gaps handled explicitly.
 */
vector<Process> fcfs(vector<Process> procs) {
    printHeader("FCFS — First Come First Serve");

    // Sort by arrival time (tie-break by PID)
    sort(procs.begin(), procs.end(), [](const Process& a, const Process& b) {
        return a.at != b.at ? a.at < b.at : a.pid < b.pid;
    });

    vector<GanttBlock> gantt;
    int time = 0;

    for (auto& p : procs) {
        // CPU may be idle before this process arrives
        if (time < p.at) {
            gantt.push_back({"IDLE", time, p.at});
            time = p.at;
        }
        gantt.push_back({"P" + to_string(p.pid), time, time + p.bt});
        time   += p.bt;
        p.ct    = time;
        p.tat   = p.ct - p.at;
        p.wt    = p.tat - p.bt;
    }

    printGantt(gantt);
    printTable(procs);
    return procs;
}

// ---------------------------------------------
//  ALGORITHM 2 — SHORTEST JOB FIRST (Non-Preemptive)
// ---------------------------------------------

/*
 * SJF: At each scheduling point pick the ready process
 * with the shortest burst time. Tie-break by arrival,
 * then PID.
 */
vector<Process> sjf(vector<Process> procs) {
    printHeader("SJF — Shortest Job First (Non-Preemptive)");

    int n = (int)procs.size();
    vector<bool> done(n, false);
    vector<GanttBlock> gantt;
    int time = 0, completed = 0;

    while (completed < n) {
        // Find all processes that have arrived and are not done
        int idx = -1;
        int minBT = INT_MAX;
        for (int i = 0; i < n; i++) {
            if (!done[i] && procs[i].at <= time) {
                // Choose shortest; tie-break by AT then PID
                if (procs[i].bt < minBT ||
                   (procs[i].bt == minBT && procs[i].at < procs[idx].at) ||
                   (procs[i].bt == minBT && procs[i].at == procs[idx].at && procs[i].pid < procs[idx].pid)) {
                    minBT = procs[i].bt;
                    idx = i;
                }
            }
        }

        if (idx == -1) {
            // CPU idle — jump to the next arriving process
            int nextAT = INT_MAX;
            for (int i = 0; i < n; i++)
                if (!done[i]) nextAT = min(nextAT, procs[i].at);
            gantt.push_back({"IDLE", time, nextAT});
            time = nextAT;
            continue;
        }

        // Schedule process idx
        gantt.push_back({"P" + to_string(procs[idx].pid), time, time + procs[idx].bt});
        time          += procs[idx].bt;
        procs[idx].ct  = time;
        procs[idx].tat = procs[idx].ct - procs[idx].at;
        procs[idx].wt  = procs[idx].tat - procs[idx].bt;
        done[idx]      = true;
        completed++;
    }

    printGantt(gantt);
    printTable(procs);
    return procs;
}

// ---------------------------------------------
//  ALGORITHM 3 — ROUND ROBIN
// ---------------------------------------------

/*
 * RR: Processes execute for at most `quantum` units.
 * A ready queue is maintained; new arrivals and
 * preempted processes are enqueued in arrival order.
 */
vector<Process> roundRobin(vector<Process> procs, int quantum) {
    printHeader("RR — Round Robin  (Quantum = " + to_string(quantum) + ")");

    int n = (int)procs.size();
    // Sort by arrival time to process arrivals in order
    sort(procs.begin(), procs.end(), [](const Process& a, const Process& b) {
        return a.at != b.at ? a.at < b.at : a.pid < b.pid;
    });

    // Reset remaining burst times
    for (auto& p : procs) p.remaining = p.bt;

    vector<GanttBlock> gantt;
    vector<int> readyQueue;          // indices into procs[]
    vector<bool> inQueue(n, false);
    int time = 0, completed = 0;
    int nextIdx = 0;                 // next process to check for arrival

    // Seed the queue with processes that arrive at time 0
    while (nextIdx < n && procs[nextIdx].at <= time) {
        readyQueue.push_back(nextIdx);
        inQueue[nextIdx] = true;
        nextIdx++;
    }

    while (completed < n) {
        if (readyQueue.empty()) {
            // CPU idle
            int nextAT = procs[nextIdx].at;
            gantt.push_back({"IDLE", time, nextAT});
            time = nextAT;
            while (nextIdx < n && procs[nextIdx].at <= time) {
                readyQueue.push_back(nextIdx);
                inQueue[nextIdx] = true;
                nextIdx++;
            }
            continue;
        }

        int idx = readyQueue.front();
        readyQueue.erase(readyQueue.begin());

        int runTime = min(quantum, procs[idx].remaining);
        gantt.push_back({"P" + to_string(procs[idx].pid), time, time + runTime});
        time                   += runTime;
        procs[idx].remaining   -= runTime;

        // Enqueue newly arrived processes BEFORE re-queueing current (if preempted)
        while (nextIdx < n && procs[nextIdx].at <= time) {
            readyQueue.push_back(nextIdx);
            inQueue[nextIdx] = true;
            nextIdx++;
        }

        if (procs[idx].remaining == 0) {
            procs[idx].ct  = time;
            procs[idx].tat = procs[idx].ct - procs[idx].at;
            procs[idx].wt  = procs[idx].tat - procs[idx].bt;
            completed++;
        } else {
            // Still has work; re-add to back of queue
            readyQueue.push_back(idx);
        }
    }

    printGantt(gantt);
    printTable(procs);
    return procs;
}

// ---------------------------------------------
//  ALGORITHM 4 — PRIORITY SCHEDULING (Non-Preemptive)
// ---------------------------------------------

/*
 * Priority: At each scheduling point pick the ready
 * process with the LOWEST priority number (= highest
 * actual priority). Tie-break by arrival, then PID.
 */
vector<Process> priorityScheduling(vector<Process> procs) {
    printHeader("PRIORITY — Priority Scheduling (Non-Preemptive)");

    int n = (int)procs.size();
    vector<bool> done(n, false);
    vector<GanttBlock> gantt;
    int time = 0, completed = 0;

    while (completed < n) {
        int idx = -1, minPri = INT_MAX;

        for (int i = 0; i < n; i++) {
            if (!done[i] && procs[i].at <= time) {
                if (procs[i].priority < minPri ||
                   (procs[i].priority == minPri && procs[i].at < procs[idx].at) ||
                   (procs[i].priority == minPri && procs[i].at == procs[idx].at && procs[i].pid < procs[idx].pid)) {
                    minPri = procs[i].priority;
                    idx = i;
                }
            }
        }

        if (idx == -1) {
            int nextAT = INT_MAX;
            for (int i = 0; i < n; i++)
                if (!done[i]) nextAT = min(nextAT, procs[i].at);
            gantt.push_back({"IDLE", time, nextAT});
            time = nextAT;
            continue;
        }

        gantt.push_back({"P" + to_string(procs[idx].pid), time, time + procs[idx].bt});
        time          += procs[idx].bt;
        procs[idx].ct  = time;
        procs[idx].tat = procs[idx].ct - procs[idx].at;
        procs[idx].wt  = procs[idx].tat - procs[idx].bt;
        done[idx]      = true;
        completed++;
    }

    printGantt(gantt);
    printTable(procs);
    return procs;
}

// ---------------------------------------------
//  BONUS — COMPARE ALL ALGORITHMS
// ---------------------------------------------

void compareAll(const vector<Process>& base) {
    printHeader("COMPARISON — All Algorithms");

    // Ask for time quantum
    int tq;
    cout << "  Enter Time Quantum for Round Robin: ";
    cin >> tq;
    cout << "\n";

    // Run all algorithms silently and collect average WT
    // (We redirect output mentally — here we just call and capture avg)
    // To avoid duplicate prints we run them in a helper that only computes:

    // FCFS
    vector<Process> p1 = base;
    sort(p1.begin(), p1.end(), [](const Process& a, const Process& b) {
        return a.at != b.at ? a.at < b.at : a.pid < b.pid;
    });
    int time = 0;
    for (auto& p : p1) {
        if (time < p.at) time = p.at;
        time += p.bt; p.ct = time; p.tat = p.ct - p.at; p.wt = p.tat - p.bt;
    }
    double wFCFS = avgWT(p1);

    // SJF — reuse the full algorithm (it prints; capture is complex without
    // redirecting stdout, so we just recompute)
    vector<Process> p2 = base;
    int n2 = (int)p2.size();
    vector<bool> done2(n2, false);
    time = 0; int comp2 = 0;
    while (comp2 < n2) {
        int idx = -1, minBT = INT_MAX;
        for (int i = 0; i < n2; i++)
            if (!done2[i] && p2[i].at <= time &&
               (p2[i].bt < minBT || (p2[i].bt == minBT && p2[i].pid < p2[idx].pid)))
                { minBT = p2[i].bt; idx = i; }
        if (idx == -1) { int nxt = INT_MAX; for (int i=0;i<n2;i++) if(!done2[i]) nxt=min(nxt,p2[i].at); time=nxt; continue; }
        time += p2[idx].bt; p2[idx].ct=time; p2[idx].tat=p2[idx].ct-p2[idx].at; p2[idx].wt=p2[idx].tat-p2[idx].bt;
        done2[idx]=true; comp2++;
    }
    double wSJF = avgWT(p2);

    // RR
    vector<Process> p3 = base;
    sort(p3.begin(), p3.end(), [](const Process& a, const Process& b) {
        return a.at != b.at ? a.at < b.at : a.pid < b.pid;
    });
    for (auto& p : p3) p.remaining = p.bt;
    vector<int> rq; vector<bool> inQ(p3.size(), false);
    time = 0; int comp3 = 0; int ni = 0;
    while (ni < (int)p3.size() && p3[ni].at <= time) { rq.push_back(ni); inQ[ni]=true; ni++; }
    while (comp3 < (int)p3.size()) {
        if (rq.empty()) { time=p3[ni].at; while(ni<(int)p3.size()&&p3[ni].at<=time){rq.push_back(ni);inQ[ni]=true;ni++;} continue; }
        int idx=rq.front(); rq.erase(rq.begin());
        int rt=min(tq,p3[idx].remaining); time+=rt; p3[idx].remaining-=rt;
        while(ni<(int)p3.size()&&p3[ni].at<=time){rq.push_back(ni);inQ[ni]=true;ni++;}
        if(p3[idx].remaining==0){p3[idx].ct=time;p3[idx].tat=p3[idx].ct-p3[idx].at;p3[idx].wt=p3[idx].tat-p3[idx].bt;comp3++;}
        else rq.push_back(idx);
    }
    double wRR = avgWT(p3);

    // Priority
    vector<Process> p4 = base;
    int n4 = (int)p4.size();
    vector<bool> done4(n4, false);
    time = 0; int comp4 = 0;
    while (comp4 < n4) {
        int idx = -1, minP = INT_MAX;
        for (int i = 0; i < n4; i++)
            if (!done4[i] && p4[i].at <= time &&
               (p4[i].priority < minP || (p4[i].priority == minP && p4[i].pid < p4[idx].pid)))
                { minP = p4[i].priority; idx = i; }
        if (idx == -1) { int nxt=INT_MAX; for(int i=0;i<n4;i++) if(!done4[i]) nxt=min(nxt,p4[i].at); time=nxt; continue; }
        time += p4[idx].bt; p4[idx].ct=time; p4[idx].tat=p4[idx].ct-p4[idx].at; p4[idx].wt=p4[idx].tat-p4[idx].bt;
        done4[idx]=true; comp4++;
    }
    double wPriority = avgWT(p4);

    // Print comparison table
    printLine('-', 52);
    cout << "  " << left
         << setw(30) << "Algorithm"
         << setw(22) << "Avg Waiting Time" << "\n";
    printLine('-', 52);

    auto row = [&](const string& name, double w) {
        cout << "  " << left << setw(30) << name
             << fixed << setprecision(2) << setw(10) << w << "\n";
    };
    row("FCFS",                          wFCFS);
    row("SJF (Non-Preemptive)",          wSJF);
    row("Round Robin (Q=" + to_string(tq) + ")", wRR);
    row("Priority (Non-Preemptive)",     wPriority);
    printLine('-', 52);

    // Find winner
    double best = min({wFCFS, wSJF, wRR, wPriority});
    string winner;
    if (best == wSJF)     winner = "SJF (Non-Preemptive)";
    else if (best == wRR) winner = "Round Robin (Q=" + to_string(tq) + ")";
    else if (best == wFCFS) winner = "FCFS";
    else                  winner = "Priority (Non-Preemptive)";

    cout << "\n  ?  Most Efficient Algorithm : " << winner
         << "  (Avg WT = " << fixed << setprecision(2) << best << ")\n\n";
}

// ---------------------------------------------
//  MAIN — MENU DRIVER
// ---------------------------------------------

int main() {
    cout << "\n";
    printLine('=');
    cout << "       CPU SCHEDULING SIMULATOR\n";
    cout << "       Operating Systems — Process Scheduler\n";
    printLine('=');

    bool running = true;
    while (running) {
        cout << "\n  SELECT AN ALGORITHM\n";
        printLine('-', 40);
        cout << "  1. FCFS   — First Come First Serve\n";
        cout << "  2. SJF    — Shortest Job First (Non-Preemptive)\n";
        cout << "  3. RR     — Round Robin\n";
        cout << "  4. PRIO   — Priority Scheduling (Non-Preemptive)\n";
        cout << "  5. COMP   — Compare All Algorithms\n";
        cout << "  6. EXIT\n";
        printLine('-', 40);
        cout << "  Your choice: ";

        int choice;
        cin >> choice;

        if (choice == 6) {
            cout << "\n  Goodbye!\n\n";
            break;
        }

        if (choice < 1 || choice > 6) {
            cout << "  [!] Invalid choice. Try again.\n";
            continue;
        }

        bool needPriority = (choice == 4 || choice == 5);
        vector<Process> procs = readProcesses(needPriority);

        switch (choice) {
            case 1: fcfs(procs);  break;
            case 2: sjf(procs);   break;
            case 3: {
                int tq;
                cout << "\n  Enter Time Quantum: ";
                cin >> tq;
                roundRobin(procs, tq);
                break;
            }
            case 4: priorityScheduling(procs); break;
            case 5: compareAll(procs);         break;
        }

        cout << "  Press ENTER to return to menu...";
        cin.ignore(); cin.get();
    }

    return 0;
}
