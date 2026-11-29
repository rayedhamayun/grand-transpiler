using System;

class Counter
{
    public dynamic count = 0;
    public dynamic step;

    public Counter(dynamic step)
    {
        this.step = step;
    }

    public dynamic tick()
    {
        count = count + step;
        return count;
    }
}

public class Prog
{
    public static void run()
    {
        Counter c = new Counter(3);
        c.tick();
        c.tick();
        Console.WriteLine(c.tick());
        c.step = -1;
        Console.WriteLine(c.tick() + c.tick());
        c.step = c.count;
        Console.WriteLine(c.tick());
    }
}
