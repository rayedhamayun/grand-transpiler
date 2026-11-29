using System;

public class Prog
{
    static int size(dynamic v)
    {
        return v.Length;
    }

    static dynamic longer(dynamic a, dynamic b)
    {
        return a.Length >= b.Length ? a : b;
    }

    public static void run()
    {
        dynamic word = "transpiler";
        Console.WriteLine(size(word));
        Console.WriteLine(size("") + size("ab"));
        Console.WriteLine(longer("short", "longest"));
        Console.WriteLine(size(longer(word, "x")) * 2);
    }
}
