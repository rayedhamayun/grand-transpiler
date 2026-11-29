using System;

public class Prog
{
    public static void run()
    {
        dynamic i = 0;
        string seen = "";
        while (i++ < 3)
        {
            seen = seen + i;
        }
        Console.WriteLine(seen + " " + i);
        dynamic j = 5;
        while (--j > 1)
        {
            seen = seen + "-" + j;
        }
        Console.WriteLine(seen + " " + j);
    }
}
