using System;

public class Prog
{
    public static void run()
    {
        dynamic first = "grand";
        dynamic second = "transpiler";
        dynamic joined = first + " " + second;
        Console.WriteLine(joined);
        if (first == "grand")
        {
            Console.WriteLine("first matches");
        }
        if (second != "grand")
        {
            Console.WriteLine("second differs");
        }
        dynamic copy = first;
        Console.WriteLine(copy == first ? "same" : "different");
    }
}
