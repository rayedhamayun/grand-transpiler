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

class Station
{
    public Counter attached = new Counter();

    public int attach(Counter c)
    {
        attached = c;
        return c.tick();
    }
}

public class Prog
{
    public static void run()
    {
        dynamic station = new Station();
        dynamic counter = new Counter();
        counter.tick();
        Console.WriteLine(station.attach(counter));
        Console.WriteLine(station.attached.count);
    }
}
