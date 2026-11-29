using System;

class Counter
{
    public int count = 0;

    public int tick()
    {
        count = count + 1;
        return count;
    }
}

class Describer
{
    public static string of(dynamic v)
    {
        if (v is Counter)
        {
            return "counter at " + v.count;
        }
        return "value " + v;
    }
}

public class Prog
{
    public static void run()
    {
        Counter c = new Counter();
        c.tick();
        Console.WriteLine(Describer.of(c));
        Console.WriteLine(Describer.of("x"));
        Console.WriteLine(Describer.of(5));
    }
}
