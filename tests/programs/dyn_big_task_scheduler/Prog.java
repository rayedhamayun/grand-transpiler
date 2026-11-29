class Task {
    String title;
    Object priority;
    Object due;
    Task next = null;

    Task(String title, Object priority, Object due) {
        this.title = title;
        this.priority = priority;
        this.due = due;
    }
}

class Queue {
    Task head = null;
    int size = 0;

    Queue add(Task t) {
        int r = Prog.rank(t.priority);
        size++;
        if (head == null || Prog.rank(head.priority) > r) {
            t.next = head;
            head = t;
            return this;
        }
        Task at = head;
        while (at.next != null && Prog.rank(at.next.priority) <= r) {
            at = at.next;
        }
        t.next = at.next;
        at.next = t;
        return this;
    }

    Task pop() {
        Task t = head;
        if (t != null) {
            head = t.next;
            size--;
        }
        return t;
    }
}

public class Prog {
    static int rank(Object p) {
        if (p instanceof Integer) {
            return (Integer) p;
        }
        if (p.equals("high")) {
            return 1;
        }
        if (p.equals("low")) {
            return 9;
        }
        return 5;
    }

    static String dueText(Object due) {
        return due == null ? "no deadline" : "due day " + due;
    }

    public static void run() {
        Queue q = new Queue();
        q.add(new Task("write report", "high", 3)).add(new Task("fix bug", 2, 1)).add(new Task("lunch", "low", null));
        q.add(new Task("review", 2, null)).add(new Task("deploy", "medium", 5)).add(new Task("email", 1, 2));
        System.out.println(q.size + " tasks");
        int day = 1;
        int late = 0;
        for (Task t = q.pop(); t != null; t = q.pop()) {
            Object due = t.due;
            boolean isLate = due != null && day > (Integer) due;
            if (isLate) {
                late++;
            }
            System.out.println("day " + day + ": " + t.title + " [" + rank(t.priority) + "] " + dueText(due) + (isLate ? " LATE" : ""));
            day++;
        }
        System.out.println(late + " late, " + q.size + " left");
    }
}
