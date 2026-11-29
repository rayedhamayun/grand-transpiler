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
    static dynamic shared = new Counter();

    static int bump()
    {
        return shared.tick();
    }

    static int peek()
    {
        return shared.count;
    }

    public static void run()
    {
        bump();
        bump();
        Console.WriteLine(peek());
        shared = new Counter();
        Console.WriteLine(bump() + peek());
    }
}
