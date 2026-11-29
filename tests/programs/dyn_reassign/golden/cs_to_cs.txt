using System;

public class Prog
{
    public static void run()
    {
        dynamic x = 1;
        Console.WriteLine(x);
        x = 10;
        Console.WriteLine(x);
        x = x + x;
        Console.WriteLine(x);
        dynamic s = "a";
        s = s + "b";
        s = "c" + s;
        Console.WriteLine(s);
    }
}
