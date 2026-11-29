public class Prog {
    static String label(Object value) {
        return "[" + value + "]";
    }

    public static void run() {
        System.out.println(label(5));
        System.out.println(label("five"));
        Object mixed = 1;
        System.out.println("now " + mixed);
        mixed = "one";
        System.out.println("now " + mixed);
    }
}
