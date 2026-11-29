using System;

public class Prog
{
    static void show(string label, bool value)
    {
        Console.WriteLine(label + (value ? " yes" : " no"));
    }

    public static void run()
    {
        dynamic a = 3;
        dynamic b = 8;
        show("lt", a < b);
        show("le", a <= 3);
        show("gt", a > b);
        show("ge", b >= 8);
        show("eq", a == 3);
        show("ne", a != b);
    }
}
