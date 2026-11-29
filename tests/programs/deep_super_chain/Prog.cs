using System;

class Vehicle
{
    protected int wheels;
    protected string name;

    public Vehicle(string name, int wheels)
    {
        this.name = name;
        this.wheels = wheels;
    }

    public virtual string describe()
    {
        return name + " on " + wheels + " wheels";
    }

    public virtual int cost()
    {
        return wheels * 100;
    }
}

class Car : Vehicle
{
    protected int doors;

    public Car(string name, int doors) : base(name, 4)
    {
        this.doors = doors;
    }

    public override string describe()
    {
        return base.describe() + ", " + doors + " doors";
    }

    public override int cost()
    {
        return base.cost() + doors * 50;
    }
}

class SportsCar : Car
{
    private bool turbo;

    public SportsCar(string name, bool turbo) : base(name, 2)
    {
        this.turbo = turbo;
    }

    public override string describe()
    {
        return base.describe() + (turbo ? ", turbo" : "");
    }

    public override int cost()
    {
        return base.cost() * 2 + (turbo ? 1000 : 0);
    }
}

public class Prog
{
    static string quote(Vehicle v)
    {
        return v.describe() + ": " + v.cost();
    }

    public static void run()
    {
        Console.WriteLine(quote(new Vehicle("cart", 2)));
        Console.WriteLine(quote(new Car("sedan", 4)));
        Console.WriteLine(quote(new SportsCar("roadster", true)));
        Console.WriteLine(quote(new SportsCar("coupe", false)));
    }
}
