public class Prog {
    static int size(Object v) {
        return ((String) v).length();
    }

    static Object longer(Object a, Object b) {
        return ((String) a).length() >= ((String) b).length() ? a : b;
    }

    public static void run() {
        Object word = "transpiler";
        System.out.println(size(word));
        System.out.println(size("") + size("ab"));
        System.out.println(longer("short", "longest"));
        System.out.println(size(longer(word, "x")) * 2);
    }
}
