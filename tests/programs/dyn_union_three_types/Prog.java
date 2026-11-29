public class Prog {
    static String describe(boolean present, String value) {
        if (!present) {
            return "nothing";
        }
        return "got " + value;
    }

    public static void run() {
        System.out.println(describe(false, ""));
        System.out.println(describe(true, "12"));
        System.out.println(describe(true, "twelve"));
        System.out.println(describe(false, ""));
    }
}
