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

public class Prog
{
    static string react(dynamic v)
    {
        if (v is Dog)
        {
            return v.describe() + " and " + v.fetch();
        }
        if (v is Animal)
        {
            return v.describe();
        }
        return "number " + v;
    }

    public static void run()
    {
        Console.WriteLine(react(new Dog()));
        Console.WriteLine(react(new Cat()));
        Console.WriteLine(react(7));
    }
}
