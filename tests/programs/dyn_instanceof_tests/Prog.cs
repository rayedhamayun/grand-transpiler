using System;

    class Animal
    {
        public string name;

        public Animal(string name)
        {
            this.name = name;
        }
    }

    class Dog : Animal
    {
        public Dog() : base("rex")
        {
        }

        public string fetch()
        {
            return "fetched";
        }
    }

    class Fish : Animal
    {
        public Fish() : base("nemo")
        {
        }
    }

    public class Prog
    {
        static string play(dynamic pet)
        {
            if (pet is Dog)
            {
                return pet.name + " " + pet.fetch();
            }
            return pet.name + " swims";
        }

        public static void run()
        {
            Console.WriteLine(play(new Dog()));
            Console.WriteLine(play(new Fish()));
        }
    }
