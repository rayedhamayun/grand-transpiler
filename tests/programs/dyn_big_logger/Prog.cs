using System;

class Metric
{
    public string name;
    public int value;

    public Metric(string name, int value)
    {
        this.name = name;
        this.value = value;
    }
}

class Entry
{
    public int level;
    public dynamic payload;
    public Entry next = null;

    public Entry(int level, dynamic payload)
    {
        this.level = level;
        this.payload = payload;
    }
}

class Log
{
    public int minLevel;
    public Entry first = null;
    public Entry last = null;
    public int debugs = 0;
    public int infos = 0;
    public int warns = 0;
    public int errors = 0;
    public int dropped = 0;

    public Log(int minLevel)
    {
        this.minLevel = minLevel;
    }

    public void write(int level, dynamic payload)
    {
        if (level < minLevel)
        {
            dropped++;
            return;
        }
        Entry e = new Entry(level, payload);
        if (last == null)
        {
            first = e;
        }
        else
        {
            last.next = e;
        }
        last = e;
        if (level == 0)
        {
            debugs++;
        }
        else if (level == 1)
        {
            infos++;
        }
        else if (level == 2)
        {
            warns++;
        }
        else
        {
            errors++;
        }
    }

    public string format(Entry e)
    {
        string head = "[" + Prog.levelName(e.level) + "] ";
        dynamic p = e.payload;
        if (p is string)
        {
            return head + p;
        }
        if (p is int)
        {
            return head + "code " + p;
        }
        return head + p.name + "=" + p.value + (p.value > 100 ? " (high)" : "");
    }

    public int flush()
    {
        int n = 0;
        Entry e = first;
        while (e != null)
        {
            Console.WriteLine(format(e));
            n++;
            e = e.next;
        }
        first = null;
        last = null;
        return n;
    }
}

public class Prog
{
    public static string levelName(int level)
    {
        if (level == 0)
        {
            return "debug";
        }
        if (level == 1)
        {
            return "info";
        }
        return level == 2 ? "warn" : "error";
    }

    public static void run()
    {
        Log log = new Log(1);
        log.write(0, "starting");
        log.write(1, "listening");
        log.write(2, 503);
        log.write(3, new Metric("latency", 250));
        log.write(1, new Metric("users", 12));
        log.write(0, 7);
        Console.WriteLine(log.flush() + " flushed, " + log.dropped + " dropped");
        log.minLevel = 0;
        log.write(0, "debug on");
        log.write(2, new Metric("queue", 101));
        log.write(1, 200);
        Console.WriteLine(log.flush() + " flushed");
        Console.WriteLine(log.debugs + " " + log.infos + " " + log.warns + " " + log.errors);
        Console.WriteLine(log.flush() + " left");
    }
}
