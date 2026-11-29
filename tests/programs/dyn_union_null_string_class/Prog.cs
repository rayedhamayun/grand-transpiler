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
    static dynamic state = null;

    static string report()
    {
        if (state == null)
        {
            return "unset";
        }
        if (state is Counter)
        {
            return "count " + state.tick();
        }
        return "label " + state;
    }

    public static void run()
    {
        Console.WriteLine(report());
        state = "ready";
        Console.WriteLine(report());
        state = new Counter();
        Console.WriteLine(report());
        Console.WriteLine(report());
    }
}
