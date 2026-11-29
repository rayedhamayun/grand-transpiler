using System;

public class Prog
{
    static dynamic best = null;

    static void offer(int score)
    {
        if (best == null || score > best)
        {
            best = score;
        }
    }

    public static void run()
    {
        Console.WriteLine(best == null ? "no best yet" : "has best");
        offer(4);
        offer(11);
        offer(7);
        Console.WriteLine("best " + best);
        Console.WriteLine(best * 2);
    }
}
