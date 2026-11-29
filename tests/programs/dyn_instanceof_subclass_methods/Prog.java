class Animal {
    String name;

    Animal(String name) {
        this.name = name;
    }

    String sound() {
        return "...";
    }

    String describe() {
        return name + " says " + sound();
    }
}

class Dog extends Animal {
    Dog() {
        super("dog");
    }

    @Override
    String sound() {
        return "woof";
    }

    String fetch() {
        return "fetched";
    }
}

class Cat extends Animal {
    Cat() {
        super("cat");
    }

    @Override
    String sound() {
        return "meow";
    }

    String purr() {
        return "purr";
    }
}

public class Prog {
    static String interact(Object pet) {
        if (pet instanceof Dog) {
            return ((Dog) pet).fetch();
        }
        if (pet instanceof Cat) {
            return ((Cat) pet).purr();
        }
        return ((Animal) pet).describe();
    }

    public static void run() {
        System.out.println(interact(new Dog()));
        System.out.println(interact(new Cat()));
        System.out.println(interact(new Animal("owl")));
    }
}
