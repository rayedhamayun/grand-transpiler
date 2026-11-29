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
        public Dog() : base("dog")
        {
        }

        public override string sound()
        {
            return "woof";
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
    }

    public class Prog
    {
        public static void run()
        {
            dynamic pet = new Dog();
            Console.WriteLine(pet.describe());
            pet = new Cat();
            Console.WriteLine(pet.describe());
            Console.WriteLine(pet.name);
        }
    }
