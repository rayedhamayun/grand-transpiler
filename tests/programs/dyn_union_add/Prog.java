public class Prog {
    static Object twice(Object value) {
        if (value instanceof Integer) {
            return (Integer) value + (Integer) value;
        }
        return (String) value + (String) value;
    }

    public static void run() {
        System.out.println(twice(21));
        System.out.println(twice("ab"));
        Object mixed = 4;
        mixed = twice(mixed);
        System.out.println(mixed);
        mixed = "x";
        mixed = twice(mixed);
        System.out.println(mixed);
    }
}
