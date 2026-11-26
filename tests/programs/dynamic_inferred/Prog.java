class Shape {
    String name;
    int sides;

    Shape(String name, int sides) {
        this.name = name;
        this.sides = sides;
    }

    String describe() {
        return name + " with " + sides + " sides";
    }
}

public class Prog {
    static int total = 0;

    static void add(int amount) {
        total += amount;
    }

    static int scale(int value, int factor) {
        return value * factor;
    }

    static String greet(String who) {
        return "hello " + who;
    }

    public static void run() {
        int count = 3;
        count = count + 4;
        System.out.println(count);
        System.out.println(scale(count, 2));
        System.out.println(greet("grand"));

        for (int i = 0; i < 3; i++) {
            add(i * 10);
        }
        System.out.println("total " + total);

        Shape shape = new Shape("triangle", 3);
        System.out.println(shape.describe());
        shape.sides = shape.sides + 1;
        System.out.println(shape.sides);
        System.out.println(shape.name + "!");

        String word = "abc";
        word = word + count;
        System.out.println(word);
        if (count > 5 && !word.equals("abc")) {
            System.out.println("both changed");
        }
        final int n = count;
        System.out.println(n - 1);
    }
}
