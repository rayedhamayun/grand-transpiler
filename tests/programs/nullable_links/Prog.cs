using System;

class Person
{
    public string name;
    public Person manager;

    public Person(string name, Person manager)
    {
        this.name = name;
        this.manager = manager;
    }

    public string chain()
    {
        return manager == null ? name : name + " > " + manager.chain();
    }

    public int depth()
    {
        int d = 0;
        Person m = manager;
        while (m != null)
        {
            d++;
            m = m.manager;
        }
        return d;
    }
}

public class Prog
{
    static Person boss(Person p)
    {
        Person top = p;
        while (top.manager != null)
        {
            top = top.manager;
        }
        return top;
    }

    static Person commonManager(Person a, Person b)
    {
        Person x = a.manager;
        while (x != null)
        {
            Person y = b.manager;
            while (y != null)
            {
                if (x == y)
                {
                    return x;
                }
                y = y.manager;
            }
            x = x.manager;
        }
        return null;
    }

    public static void run()
    {
        Person ceo = new Person("ceo", null);
        Person vp = new Person("vp", ceo);
        Person lead = new Person("lead", vp);
        Person dev = new Person("dev", lead);
        Person ops = new Person("ops", vp);
        Person loner = new Person("loner", null);
        Console.WriteLine(dev.chain() + " (" + dev.depth() + ")");
        Console.WriteLine(boss(ops).name + " " + boss(loner).name);
        Person c = commonManager(dev, ops);
        Console.WriteLine(c == null ? "none" : c.name);
        Person d = commonManager(dev, loner);
        Console.WriteLine(d == null ? "none" : d.name);
        lead.manager = null;
        Console.WriteLine(dev.chain() + " " + boss(dev).name);
    }
}
