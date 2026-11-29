using System;

public class Prog
{
    public static void run()
    {
        dynamic ready = false;
        dynamic tries = 0;
        while (!ready)
        {
            tries++;
            ready = tries >= 3;
        }
        Console.WriteLine("tries " + tries);
        dynamic flag = tries > 2;
        Console.WriteLine(flag ? "flag on" : "flag off");
    }
}
