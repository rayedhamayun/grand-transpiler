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

class Robot
{
    public string describe()
    {
        return "beep";
    }
}

public class Prog
{
    static string talk(dynamic v)
    {
        return v.describe();
    }

    public static void run()
    {
        dynamic v = new Dog("rex");
        Console.WriteLine(talk(v));
        v = new Robot();
        Console.WriteLine(talk(v));
        v = new Cat("kit");
        Console.WriteLine(talk(v));
    }
}
