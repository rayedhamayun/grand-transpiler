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
    static dynamic current = "idle";

    static string step()
    {
        if (current is Counter)
        {
            return "ticked " + current.tick();
        }
        current = current + "!";
        return "text " + current;
    }

    public static void run()
    {
        Console.WriteLine(step());
        current = new Counter();
        Console.WriteLine(step());
        Console.WriteLine(step());
    }
}
