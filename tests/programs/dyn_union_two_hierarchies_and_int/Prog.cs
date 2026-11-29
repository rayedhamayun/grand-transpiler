using System;

abstract class Animal
{
    public string name;

    public Animal(string name)
    {
        this.name = name;
    }

    public abstract string sound();

    public string describe()
    {
        return name + " says " + sound();
    }
}

class Dog : Animal
{
    public Dog(string name) : base(name)
    {
    }

    public override string sound()
    {
        return "woof";
    }

    public string fetch()
    {
        return name + " fetches";
    }
}

class Cat : Animal
{
    public int lives = 9;

    public Cat(string name) : base(name)
    {
    }

    public override string sound()
    {
        return "meow";
    }
}

abstract class Vehicle
{
    public abstract int wheels();
}

class Car : Vehicle
{
    public override int wheels()
    {
        return 4;
    }
}

class Bike : Vehicle
{
    public override int wheels()
    {
        return 2;
    }
}

public class Prog
{
    static string describe(dynamic v)
    {
        if (v is Animal)
        {
            return v.describe();
        }
        if (v is Vehicle)
        {
            return "vehicle with " + v.wheels() + " wheels";
        }
        return "count " + (v + 1);
    }

    public static void run()
    {
        dynamic v = new Dog("rex");
        Console.WriteLine(describe(v));
        v = new Car();
        Console.WriteLine(describe(v));
        v = 41;
        Console.WriteLine(describe(v));
        v = new Cat("tom");
        Console.WriteLine(describe(v));
        v = new Bike();
        Console.WriteLine(describe(v));
    }
}
