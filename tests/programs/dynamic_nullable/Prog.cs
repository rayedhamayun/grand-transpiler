using System;

public class Prog
{
    static dynamic best = null;

    static void consider(int value)
    {
        if (best == null || value > best)
        {
            best = value;
        }
    }

    static string describe(dynamic found)
    {
        if (found == null)
        {
            return "nothing";
        }
        return "found " + found;
    }

    public static void run()
    {
        Console.WriteLine(describe(best));
        consider(3);
        consider(9);
        consider(4);
        Console.WriteLine(describe(best));
        Console.WriteLine(best + 1);

        dynamic note = null;
        if (note == null)
        {
            Console.WriteLine("no note yet");
        }
        note = "ready";
        Console.WriteLine(note + "!");

        dynamic empty = null;
        if (empty == null)
        {
            Console.WriteLine("still empty");
        }
    }
}
