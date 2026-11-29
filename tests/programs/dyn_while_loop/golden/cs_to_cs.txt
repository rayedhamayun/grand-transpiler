using System;

public class Prog
{
    public static void run()
    {
        dynamic n = 27;
        dynamic steps = 0;
        while (n != 1)
        {
            if (n % 2 == 0)
            {
                n = n / 2;
            }
            else
            {
                n = 3 * n + 1;
            }
            steps++;
        }
        Console.WriteLine(steps);
    }
}
