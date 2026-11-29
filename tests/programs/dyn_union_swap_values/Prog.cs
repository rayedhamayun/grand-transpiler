using System;

public class Prog
{
    static string show(dynamic v)
    {
        return v is int ? "n" + v : "s" + v;
    }

    public static void run()
    {
        dynamic a = 1;
        dynamic b = "one";
        Console.WriteLine(show(a) + " " + show(b));
        dynamic t = a;
        a = b;
        b = t;
        Console.WriteLine(show(a) + " " + show(b));
        t = a;
        a = b;
        b = t;
        Console.WriteLine(show(a) + " " + show(b));
    }
}
