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

public class Prog
{
    static dynamic advance(dynamic v)
    {
        if (v is int)
        {
            v += 5;
            return v;
        }
        v.tick();
        return v;
    }

    public static void run()
    {
        dynamic n = advance(10);
        Console.WriteLine(n is int ? "number " + n : "other");
        dynamic c = advance(new Counter());
        Console.WriteLine(c is Counter ? "counter " + c.count : "other");
    }
}
