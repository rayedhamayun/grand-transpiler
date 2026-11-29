using System;

class Task
{
    public string title;
    public dynamic priority;
    public dynamic due;
    public Task next = null;

    public Task(string title, dynamic priority, dynamic due)
    {
        this.title = title;
        this.priority = priority;
        this.due = due;
    }
}

class Queue
{
    public Task head = null;
    public int size = 0;

    public Queue add(Task t)
    {
        int r = Prog.rank(t.priority);
        size++;
        if (head == null || Prog.rank(head.priority) > r)
        {
            t.next = head;
            head = t;
            return this;
        }
        Task at = head;
        while (at.next != null && Prog.rank(at.next.priority) <= r)
        {
            at = at.next;
        }
        t.next = at.next;
        at.next = t;
        return this;
    }

    public Task pop()
    {
        Task t = head;
        if (t != null)
        {
            head = t.next;
            size--;
        }
        return t;
    }
}

public class Prog
{
    public static int rank(dynamic p)
    {
        if (p is int)
        {
            return p;
        }
        if (p == "high")
        {
            return 1;
        }
        if (p == "low")
        {
            return 9;
        }
        return 5;
    }

    static string dueText(dynamic due)
    {
        return due == null ? "no deadline" : "due day " + due;
    }

    public static void run()
    {
        Queue q = new Queue();
        q.add(new Task("write report", "high", 3)).add(new Task("fix bug", 2, 1)).add(new Task("lunch", "low", null));
        q.add(new Task("review", 2, null)).add(new Task("deploy", "medium", 5)).add(new Task("email", 1, 2));
        Console.WriteLine(q.size + " tasks");
        int day = 1;
        int late = 0;
        Task t = q.pop();
        while (t != null)
        {
            dynamic due = t.due;
            bool isLate = due != null && day > due;
            if (isLate)
            {
                late++;
            }
            Console.WriteLine("day " + day + ": " + t.title + " [" + rank(t.priority) + "] " + dueText(due) + (isLate ? " LATE" : ""));
            day++;
            t = q.pop();
        }
        Console.WriteLine(late + " late, " + q.size + " left");
    }
}
