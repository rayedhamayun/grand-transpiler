using System;

class Truck
{
    public string label = "truck";
    public int wheels = 18;
}

class Bike
{
    public string label = "bike";
    public int wheels = 2;
}

public class Prog
{
    static string describe(dynamic v)
    {
        return v.label + " on " + v.wheels + " wheels";
    }

    public static void run()
    {
        Console.WriteLine(describe(new Truck()));
        Console.WriteLine(describe(new Bike()));
    }
}
