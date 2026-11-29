using System;

public class Prog
{
    static dynamic find(int target, int limit)
    {
        for (int i = 0; i < limit; i++)
        {
            if (i * i == target)
            {
                return i;
            }
        }
        return null;
    }

    static void report(int target)
    {
        dynamic root = find(target, 20);
        if (root == null)
        {
            Console.WriteLine(target + " is not a square");
        }
        else
        {
            Console.WriteLine(target + " is " + root + " squared");
        }
    }

    public static void run()
    {
        report(49);
        report(50);
        report(0);
    }
}
