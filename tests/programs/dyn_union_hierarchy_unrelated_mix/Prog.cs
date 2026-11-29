using System;

class Animal
{
    public string name;

    public Animal(string name)
    {
        this.name = name;
    }

    public virtual string sound()
    {
        return "...";
    }

    public string describe()
    {
        return name + " says " + sound();
    }
}

class Dog : Animal
{
    public Dog() : base("dog")
    {
    }

    public override string sound()
    {
        return "woof";
    }

    public string fetch()
    {
        return "fetched";
    }
}

class Cat : Animal
{
    public Cat() : base("cat")
    {
    }

    public override string sound()
    {
        return "meow";
    }

    public string purr()
    {
        return "purr";
    }
}

class Robot
{
    public string label = "unit";

    public string describe()
    {
        return "robot beeps";
    }
}

public class Prog
{
    static string speak(dynamic v)
    {
        return v.describe();
    }

    public static void run()
    {
        Console.WriteLine(speak(new Dog()));
        Console.WriteLine(speak(new Cat()));
        Console.WriteLine(speak(new Robot()));
    }
}
