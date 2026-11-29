using System;

class Meter
{
    private dynamic reading;

    public Meter(dynamic start)
    {
        reading = start;
    }

    public dynamic value()
    {
        return reading;
    }

    public Meter advance(dynamic by)
    {
        reading = reading + by;
        return this;
    }
}

public class Prog
{
    public static void run()
    {
        Meter m = new Meter(100);
        Console.WriteLine(m.value() + 1);
        m.advance(5).advance(-2);
        Console.WriteLine(m.value() * 2);
        Meter n = new Meter(m.value() - 100);
        Console.WriteLine(n.advance(m.value()).value());
    }
}
