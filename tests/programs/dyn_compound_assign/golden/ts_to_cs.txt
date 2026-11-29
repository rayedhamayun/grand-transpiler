using System;

public class Prog
{
    public static void run()
    {
        dynamic n = 10;
        n += 5;
        Console.WriteLine(n);
        n -= 3;
        Console.WriteLine(n);
        n *= 4;
        Console.WriteLine(n);
        n %= 7;
        Console.WriteLine(n);
        dynamic text = "x";
        text += "y";
        text += 1;
        Console.WriteLine(text);
    }
}
