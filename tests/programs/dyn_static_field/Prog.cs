using System;

class Registry
{
    public static dynamic total = 0;
    public static dynamic names = "";

    public static void add(dynamic name)
    {
        Registry.total = Registry.total + 1;
        Registry.names = Registry.names + name + ";";
    }
}

public class Prog
{
    public static void run()
    {
        Registry.add("a");
        Registry.add("b");
        Console.WriteLine(Registry.total);
        Console.WriteLine(Registry.names);
    }
}
