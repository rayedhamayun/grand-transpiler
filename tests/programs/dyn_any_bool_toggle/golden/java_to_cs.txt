using System;

public class Prog
{
    public static void run()
    {
        dynamic on = false;
        int flips = 0;
        for (int i = 0; i < 5; i++)
        {
            on = !on;
            if (on)
            {
                flips++;
            }
        }
        Console.WriteLine(flips + (on ? " on" : " off"));
        dynamic both = on && flips > 2;
        Console.WriteLine(both ? "both" : "not both");
    }
}
