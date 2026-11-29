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
    public static void run()
    {
        dynamic first = new Counter();
        dynamic second = first;
        first.tick();
        second.tick();
        Console.WriteLine(first.count + " " + second.count);
        Console.WriteLine(object.Equals(first, second) ? "same object" : "different objects");
    }
}
