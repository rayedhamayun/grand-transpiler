using System;

public class Prog
{
    public static void run()
    {
        dynamic token = 3;
        int rounds = 0;
        while (!(token is string) || token != "done")
        {
            rounds++;
            if (rounds >= 3)
            {
                token = "done";
            }
            else
            {
                token = rounds;
            }
        }
        Console.WriteLine("rounds " + rounds + " ended with " + token);
        dynamic n = 0;
        do
        {
            n = n + 2;
        } while (n < 7);
        Console.WriteLine(n);
    }
}
