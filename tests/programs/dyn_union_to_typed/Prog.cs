using System;

public class Prog
{
    static int half(int n)
    {
        return n / 2;
    }

    public static void run()
    {
        dynamic v = "start";
        Console.WriteLine(v);
        v = 30;
        int n = v;
        Console.WriteLine(half(n));
        Console.WriteLine(half(v));
    }
}
