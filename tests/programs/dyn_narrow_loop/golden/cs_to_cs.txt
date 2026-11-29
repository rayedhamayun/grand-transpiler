using System;

public class Prog
{
    public static void run()
    {
        dynamic x = 0;
        while (x is int && x < 4)
        {
            x = x + 1;
        }
        Console.WriteLine(x);
        x = "end";
        Console.WriteLine(x);
    }
}
