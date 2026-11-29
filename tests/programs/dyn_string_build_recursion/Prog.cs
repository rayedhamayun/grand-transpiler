using System;

public class Prog
{
    static dynamic countdown(dynamic n, dynamic acc)
    {
        if (n == 0)
        {
            return acc + "go";
        }
        return countdown(n - 1, acc + n + " ");
    }

    public static void run()
    {
        Console.WriteLine(countdown(3, ""));
        Console.WriteLine(countdown(1, ">"));
    }
}
