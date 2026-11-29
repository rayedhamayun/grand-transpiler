using System;

abstract class Handler
{
    public abstract dynamic handle(dynamic input);

    public dynamic twice(dynamic input)
    {
        return handle(handle(input));
    }
}

class Adder : Handler
{
    public override dynamic handle(dynamic input)
    {
        return input + 3;
    }
}

public class Prog
{
    public static void run()
    {
        Handler h = new Adder();
        Console.WriteLine(h.handle(1));
        Console.WriteLine(h.twice(10));
    }
}
