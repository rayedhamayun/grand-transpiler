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

public class Prog
{
    static string intro(dynamic a)
    {
        string line = a.describe() + " (" + a.name.Length + " letters)";
        if (a is Dog)
        {
            line = line + ", " + a.fetch();
        }
        if (a is Cat)
        {
            line = line + ", " + a.lives + " lives";
        }
        return line;
    }

    public static void run()
    {
        Console.WriteLine(intro(new Dog("rex")));
        Console.WriteLine(intro(new Cat("whiskers")));
        dynamic pet = new Dog("fido");
        pet.name = pet.name + "!";
        Console.WriteLine(intro(pet));
    }
}
