using System;

public class Prog
{
    public static void run()
    {
        dynamic a = 5;
        dynamic b = a;
        dynamic c = b;
        c = c * 3;
        dynamic d = c;
        Console.WriteLine(d);
        dynamic e = d + a;
        Console.WriteLine(e);
    }
}
