using System;

public class Prog
{
    public static void run()
    {
        dynamic x = null;
        if (x is null)
        {
            Console.WriteLine("empty");
        }
        x = 3;
        if (!(x is null))
        {
            Console.WriteLine(x + 1);
        }
    }
}
