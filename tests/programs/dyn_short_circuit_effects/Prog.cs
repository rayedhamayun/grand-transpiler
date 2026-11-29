using System;

public class Prog
{
    static int calls = 0;

    static bool check(bool result)
    {
        calls = calls + 1;
        return result;
    }

    public static void run()
    {
        dynamic yes = true;
        dynamic no = false;
        if (no && check(true))
        {
            Console.WriteLine("never");
        }
        if (yes || check(true))
        {
            Console.WriteLine("short");
        }
        if (yes && check(true))
        {
            Console.WriteLine("both");
        }
        Console.WriteLine("calls " + calls);
    }
}
