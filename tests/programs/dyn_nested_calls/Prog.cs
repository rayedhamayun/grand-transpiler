using System;

public class Prog
{
    static dynamic inc(dynamic x)
    {
        return x + 1;
    }

    static dynamic dbl(dynamic x)
    {
        return x * 2;
    }

    static dynamic tag(dynamic x)
    {
        return "v" + x;
    }

    public static void run()
    {
        Console.WriteLine(tag(dbl(inc(4))));
        Console.WriteLine(inc(dbl(inc(dbl(1)))));
    }
}
