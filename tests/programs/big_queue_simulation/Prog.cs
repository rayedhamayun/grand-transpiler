using System;

class Rng
{
    public int seed;

    public Rng(int seed)
    {
        this.seed = seed;
    }

    public int next()
    {
        seed = (seed * 75 + 74) % 65537;
        return seed;
    }

    public int below(int n)
    {
        return next() % n;
    }
}

class Customer
{
    public int id;
    public int arrival;
    public int work;
    public Customer next = null;

    public Customer(int id, int arrival, int work)
    {
        this.id = id;
        this.arrival = arrival;
        this.work = work;
    }
}

class Teller
{
    public string name;
    public int busyUntil = 0;
    public int served = 0;
    public int worked = 0;

    public Teller(string name)
    {
        this.name = name;
    }
}

class Line
{
    public Customer head = null;
    public Customer tail = null;
    public int length = 0;
    public int longest = 0;

    public void join(Customer c)
    {
        if (tail == null)
        {
            head = c;
        }
        else
        {
            tail.next = c;
        }
        tail = c;
        length++;
        if (length > longest)
        {
            longest = length;
        }
    }

    public Customer leave()
    {
        Customer c = head;
        if (c != null)
        {
            head = c.next;
            if (head == null)
            {
                tail = null;
            }
            length--;
        }
        return c;
    }
}

public class Prog
{
    public static void run()
    {
        Rng rng = new Rng(2024);
        Line line = new Line();
        Teller a = new Teller("A");
        Teller b = new Teller("B");
        int ids = 0;
        int totalWait = 0;
        int maxWait = 0;
        int served = 0;
        for (int tick = 1; tick <= 40; tick++)
        {
            if (rng.below(10) < 6)
            {
                ids++;
                line.join(new Customer(ids, tick, 1 + rng.below(5)));
            }
            int t = 0;
            while (t < 2)
            {
                Teller teller = t == 0 ? a : b;
                if (teller.busyUntil <= tick && line.length > 0)
                {
                    Customer c = line.leave();
                    int wait = tick - c.arrival;
                    totalWait += wait;
                    if (wait > maxWait)
                    {
                        maxWait = wait;
                    }
                    teller.busyUntil = tick + c.work;
                    teller.served++;
                    teller.worked += c.work;
                    served++;
                }
                t++;
            }
            if (tick % 10 == 0)
            {
                Console.WriteLine("tick " + tick + ": " + ids + " arrived, " + served + " served, " + line.length + " waiting");
            }
        }
        Console.WriteLine("A served " + a.served + " (" + a.worked + " ticks), B served " + b.served + " (" + b.worked + " ticks)");
        Console.WriteLine("average wait " + (served == 0 ? 0 : totalWait / served) + ", longest wait " + maxWait + ", longest line " + line.longest);
    }
}
