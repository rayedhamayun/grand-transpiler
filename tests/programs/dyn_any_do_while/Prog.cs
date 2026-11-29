using System;

public class Prog
{
    public static void run()
    {
        dynamic n = 5;
        dynamic acc = "";
        do
        {
            acc = acc + n;
            n = n - 1;
        } while (n > 0);
        Console.WriteLine(acc);
        dynamic steps = 0;
        do
        {
            steps += 10;
        } while (steps < 5);
        Console.WriteLine(steps + n);
    }
}
