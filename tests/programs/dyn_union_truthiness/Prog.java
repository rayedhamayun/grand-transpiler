public class Prog {
    static String present(Object value) {
        if (value instanceof Integer) {
            return (Integer) value != 0 ? "present" : "empty";
        }
        return !((String) value).equals("") ? "present" : "empty";
    }

    public static void run() {
        System.out.println(present(0));
        System.out.println(present(9));
        System.out.println(present(""));
        System.out.println(present("hi"));
    }
}
