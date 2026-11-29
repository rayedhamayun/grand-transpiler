using System;

public class Prog
{
    public static void run()
    {
        dynamic low = 2;
        dynamic high = 9;
        dynamic name = "mid";
        if (low < 5 && high > 5)
        {
            Console.WriteLine("straddles");
        }
        if (low > 5 || name == "mid")
        {
            Console.WriteLine("either");
        }
        dynamic both = low < high && name != "";
        Console.WriteLine(both ? "both" : "not both");
    }
}
