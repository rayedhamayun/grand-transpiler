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
    static string state(dynamic v, dynamic other)
    {
        if (v == null)
        {
            return "missing";
        }
        return object.Equals(v, other) ? "matches" : "differs";
    }

    public static void run()
    {
        Counter a = new Counter();
        Counter b = new Counter();
        Console.WriteLine(state(null, a));
        Console.WriteLine(state(a, a));
        Console.WriteLine(state(a, b));
    }
}
