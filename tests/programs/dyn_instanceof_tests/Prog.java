class Animal {
    String name;

    Animal(String name) {
        this.name = name;
    }
}

class Dog extends Animal {
    Dog() {
        super("rex");
    }

    String fetch() {
        return "fetched";
    }
}

class Fish extends Animal {
    Fish() {
        super("nemo");
    }
}

public class Prog {
    static String play(Animal pet) {
        if (pet instanceof Dog) {
            return pet.name + " " + ((Dog) pet).fetch();
        }
        return pet.name + " swims";
    }

    public static void run() {
        System.out.println(play(new Dog()));
        System.out.println(play(new Fish()));
    }
}
