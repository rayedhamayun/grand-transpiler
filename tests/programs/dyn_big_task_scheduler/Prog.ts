class Task {
    title: string;
    priority: any;
    due: any;
    next: Task | null = null;

    constructor(title: string, priority: any, due: any) {
        this.title = title;
        this.priority = priority;
        this.due = due;
    }
}

function rank(p: any): number {
    if (typeof p === "number") {
        return p;
    }
    if (p === "high") {
        return 1;
    }
    if (p === "low") {
        return 9;
    }
    return 5;
}

function dueText(due: any): string {
    return due === null ? "no deadline" : "due day " + due;
}

class Queue {
    head: Task | null = null;
    size = 0;

    add(t: Task): Queue {
        const r = rank(t.priority);
        this.size++;
        if (this.head === null || rank(this.head.priority) > r) {
            t.next = this.head;
            this.head = t;
            return this;
        }
        let at = this.head;
        while (at.next !== null && rank(at.next.priority) <= r) {
            at = at.next;
        }
        t.next = at.next;
        at.next = t;
        return this;
    }

    pop(): Task | null {
        const t = this.head;
        if (t !== null) {
            this.head = t.next;
            this.size--;
        }
        return t;
    }
}

export function run(): void {
    const q = new Queue();
    q.add(new Task("write report", "high", 3)).add(new Task("fix bug", 2, 1)).add(new Task("lunch", "low", null));
    q.add(new Task("review", 2, null)).add(new Task("deploy", "medium", 5)).add(new Task("email", 1, 2));
    console.log(q.size + " tasks");
    let day = 1;
    let late = 0;
    let t = q.pop();
    while (t !== null) {
        const due = t.due;
        const isLate = due !== null && day > due;
        if (isLate) {
            late++;
        }
        console.log("day " + day + ": " + t.title + " [" + rank(t.priority) + "] " + dueText(due) + (isLate ? " LATE" : ""));
        day++;
        t = q.pop();
    }
    console.log(late + " late, " + q.size + " left");
}
