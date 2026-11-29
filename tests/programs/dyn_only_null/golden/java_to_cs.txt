using System;

public class Prog
{
    public static void run()
    {
        dynamic nothing = null;
        if (nothing == null)
        {
            Console.WriteLine("it is null");
        }
        dynamic alias = nothing;
        Console.WriteLine(alias == null ? "still null" : "changed");
    }
}
