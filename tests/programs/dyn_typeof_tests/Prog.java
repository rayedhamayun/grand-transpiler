public class Prog {
    static String kind(Object value) {
        if (value instanceof Integer) {
            return "number " + ((Integer) value + 1);
        }
        if (value instanceof String) {
            return "string " + value;
        }
        return "something else";
    }

    public static void run() {
        System.out.println(kind(41));
        System.out.println(kind("abc"));
        System.out.println(kind(true));
    }
}
