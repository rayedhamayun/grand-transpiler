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
    static string interact(dynamic pet)
    {
        if (pet is Dog)
        {
            return pet.fetch();
        }
        if (pet is Cat)
        {
            return pet.purr();
        }
        return pet.describe();
    }

    public static void run()
    {
        Console.WriteLine(interact(new Dog()));
        Console.WriteLine(interact(new Cat()));
        Console.WriteLine(interact(new Animal("owl")));
    }
}
