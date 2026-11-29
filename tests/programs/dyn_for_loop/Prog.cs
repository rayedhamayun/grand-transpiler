using System;

public class Prog
{
    public static void run()
    {
        dynamic sum = 0;
        for (dynamic i = 1; i <= 10; i++)
        {
            sum += i;
        }
        Console.WriteLine(sum);
        dynamic line = "";
        for (dynamic j = 0; j < 4; j++)
        {
            line = line + j;
        }
        Console.WriteLine(line);
    }
}
